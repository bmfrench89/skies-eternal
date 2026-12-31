# The regression bot

A bot that starts from any save and works through what the game holds, for regression
testing wider than the replay suite's 28 sessions can reach. The design (2026-12-21,
"A regression bot for Skies Eternal: design") has six phases; this page covers what is
built. The pilot ([routes.md](routes.md)) follows what Endymion played; the bot covers
what he did not.

## Phase 1: the map tour

`tools/bot/maptour.py` makes one short run from each card in the play folder
(`SKIES_PLAY`, default `~/projects/skies-play`): load the save, wait for free control,
roam on foot or sail the ship for 3,000 frames, a capture every 300. The runs are
replay-suite sessions, so `regress.py` records and compares them as it does its own
(the development notes), and a tour of one build against another is a picture and
state check on every place the cards stand in.

```
tools/bot/maptour.py starts [--each-save]          # what the play folder gives
tools/bot/maptour.py record [--build PRESET] [--label LABEL] [--each-save] [--encounters]
tools/bot/maptour.py report maptour-<label>
tools/bot/maptour.py sheet maptour-<label>         # contact sheet of the small captures
tools/regress/regress.py compare maptour-<A> maptour-<B>
```

**Starts.** A start is one save. Each card folder gives one: its newest save (the time
the card stamps on the file, GCI +0x28) that no folder before it already gave, since a
session's folder of saves often ends where the next session's card begins. A folder
with no card, or whose every save another folder gave, is listed as left out with why.
`--each-save` makes every save a start, each save held by several folders once.

**A run.** Each start's save is imported into an empty card (`--import-card`, so it is
file #1 whatever its number was), `tools/routes/load-save.txt` presses Continue, slot A,
the file and Yes, and from frame 2100 the autopilot's `tour 2400 3000` step
([autopilot.md](autopilot.md)) waits up to 2,400 frames for free control, then roams
3,000 frames from it. The run is 5,400 frames, captures from 2400 to 5400. Random
battles are off (`--no-encounters`); `--encounters` turns them on with `--easy-battles`.
Under `--fast` a run repeats exactly, so two records of one build compare equal.

**What it checks.** The record fails a start whose run crashed, logged a FATAL line or
never had free control (the `tour:` line the session's `log_has` asks for). The tour's
watchdogs are listed, not failed: 900 free frames within 10 units of one spot (the roam
walked into a corner, or something holds the player), and 1,800 frames without control
outside a battle (a scene the roam's A presses do not move on). `report` writes
`tour.md` and `tour.json` into the record: for each start the frame control came, the
map then (route number, word and letter; `(ship)` when flown), the maps entered after,
how far the player moved and the verdict. `compare` between two builds' tours is the
replay suite's: RNG traces, GX traces, captures and the card, per start.

The tour's list (`build/bot/maptour/sessions.json`, copied into each record) names
Endymion's cards and stays out of git, with the records.

## Phase 2: the explorer on foot

The pilot's `explore FRAMES [FROM]` goal ([routes.md](routes.md)) takes its targets from the
loaded map's own data rather than a recording (`src/devtools/explore.c`); the pilot's
sensing is shared through `src/devtools/sense.c`, and the declarations of all of them are in
`src/devtools/bot.h`.

```
tools/bot/content.py census --disc <extracted disc>   # the disc's entries, build/bot/census.json
tools/bot/explore.py run <start> [--frames 100000] [--label LABEL]
tools/bot/explore.py compare <label A> <label B> [--start <start>]
```

**Targets.** On each map (route number and letter) the explorer lists the area script's
entries `M03000` to `M04999` (talk: a person, a chest, a door, a switch, started with A) and
`M06000` to `M06999` (exits, started by walking into them), and the ends of the ladders,
ropes and monkey bars (climbs). A target's place is its live volume in the map's collision
list (`collision_volume_list`: the key at +0x08 is the entry's number, for people too), which
moves with the person. An entry whose object is loaded but has no live volume is absent: the
person isn't there at this point of the story. Whether an entry is open is asked as the
game asks it: `script_entry_test_number` evaluates the entry's condition (its first operand),
so it answers for an entry nobody has touched yet. The expression machine draws no random
numbers, so asking changes nothing. Conditions and volumes are read again at every pick.

**What can be started from here** is the game's own answer, not a radius
(`skies_nav_reach`, `src/devtools/navigate.c`). The walkable floor is flooded from the player,
and at each point reached the player's volume lists are put there and tested against the
target's as `field_ship_nearest_target` does: the front list (+0x1C0), facing it, for A; the
body's (+0x1BC) for an exit. Where another volume is nearer, A takes that one, so a place
where the target wins is preferred. A ladder can only be got on from one side (`point_sector_from_facing_origin`).
What was moved for the test is put back.

**Places.** One map can hold several places joined by doors, ladders and scripts that move the
player: a house on Pirate Isle is on the island's own map. Whenever the player is carried
elsewhere the floor is flooded again, and what took them there is a passage, whose far side
is remembered.

**Starts.** `explore.py` writes `explore N 2100`: the load route (`load-save.txt`) has the
pad until frame 2100, and the explorer begins once the field shows a map other than the
title's (map 299, a field map with a player and free control).

**Choosing**, among what can be started from here, the nearest of the first sort there is any of:

1. an open talk target not started, other than a door;
2. one of those, or a climb, whose walk failed here, once more and from another spot;
3. a climb, then a door (`M040nn`, `M042nn`): they lead elsewhere;
4. the way out of a house (exit `M060nn` with a door `M040nn`);
5. a passage that leads, over any number of passages, to something other than an exit not started;
6. an exit not taken: it may leave the map;
7. a passage that leads to an exit not taken, or to a place to look for someone missing, then an exit that leads, over any number of known maps, to one with something left;
8. the first option of a thing's yes-or-no question (below): here, then beyond a passage, then on another known map;
9. boarding the ship (`M04444`), which ends the run: flying is a later phase.

Someone who came into a house after the explorer had been there is looked for where something
within 30 units was reached before. A passage taken twice with nothing new started in between is not taken again until something
is. Where two walks to a target failed, places within 6 units of theirs are out: the game's test
reaches through thin walls, and the way to start it is then from the other side, in another
place. The explorer waits 12 free frames before a pick (40 on a new map), since an entry can take
control some frames after it starts.

**Starting it.** The pilot walks a path planned round people and other open exits
(`explore_target`, `pilot.c`), and stops as soon as the game's test has taken the target for
six frames. For A it then turns to it and presses only while the test, asked the way the
player really faces, takes the target. A question is answered with its first option not yet
given, by its hash, and a talk target whose question has options left is started again, up
to four times. A question with two options that a thing asks (an entry from `M04000`, not a person)
is refused first, with its last option, since its first may take the player away for good (Shrine
Island's "return to the ship?", 2026-12-25); the first is given once nothing else is left. Boarding's own
question (`M04444`) gets its first option at once, being picked last already. A shop or save menu gets B after 600 frames; 9,000 frames without free
control fail the run.

**How a target can end**, in the log's last lines and the report:

| State | Meaning |
| --- | --- |
| done | its entry started (a climb: off at the other end) |
| gave-up | the game's test takes it, and A or the touch started nothing or something else |
| failed | the walk to it failed each time |
| no-way | no place it can be started from was reached; the log says how near the floor came |
| todo | it could be started, and the run ended first |
| closed | the entry's condition is false at this point of the story |
| absent | its object is loaded, with no live volume |
| no-object | the script has the entry and the map has nothing with its key |

Only gave-up, failed and todo can be the bot's own fault; no-way needs a look.

**What it writes.** `--explore-log` gets each map's target list, each pick and its outcome (a
capture with each miss), where each exit led, each answer, and every target's end state.
`content.py report` turns the event trace and that log into the content covered: maps
entered, talk and exit entries started against the census's count for each map's script
(`me<route word><letter>`), and what is open and not started. Nothing draws from the game's
random stream and the explorer keeps no generator, so a run under `--fast` repeats exactly:
`explore.py compare` checks two runs' event traces and explorer logs line for line.

## Phase 3: battles

The pilot's `battles POLICY` line hands every battle after it to the battle driver
(`src/devtools/battle_driver.c`); `src/devtools/battle_watch.c` writes what happens into the
`--trace-events` file ([routes.md](routes.md) has the lines). Without a `battles` line a route's
battles are A every 20 frames, as before.

```
tools/bot/battles.py zone <start> [--zone N] [--policy win|cover|endure]   # every formation of the map
tools/bot/battles.py moves <start> <formation> <stage> [--lineup 0,1,2,3]  # every spell and S-move
tools/bot/battles.py endure <start> <number> <stage> [--event]             # one enemy's moves
tools/bot/battles.py report <run folder>
tools/bot/battles.py compare <run folder A> <run folder B>
tools/bot/explore.py run <start> --encounters                              # exploring, random battles on
```

**Read, press once, check.** Each frame the driver reads the menu that has the input
(`battle_menu_view` in `src/game/battle/battle_access.c`: which menu, its state, its cursor, its
page and entries, and whether it takes a press now) and works out the one press that brings
it nearer the member's order. It holds the button until something in that reading changes,
lets go for three frames, and reads again. Nothing is counted out beforehand, so an entry
that moved (a spell learned, a menu sorted another way) is still found. A press unanswered
for 20 frames is a miss: a `missed` line, and another try. An order the menu will not take
is a `refused` line, and the member attacks. `battles.py report` fails a run with either.

**Policies.**

| Policy | What each member does |
| --- | --- |
| `win` | Attacks. |
| `cover` | What nobody has done in the run and the member can pay for: spells, S-moves, items, Focus, Guard and Attack, each once. A member with nothing new to do attacks, or Focuses while another's new move waits for Spirit, or could be paid for and is not ordered yet, since the party shares one gauge; after 24 rounds with nothing new it stops saving. The moves that kill outright (spells 19 and 33 to 35, S-move 0x2D) go last. |
| `endure` | Guards while the enemies are given moves new to them. After six rounds with none, everyone attacks for a round, since many programs ask for the enemy's HP. Once every move is seen, or after 120 rounds, `win`. |
| `queue` | The route's `order` lines, then Guard. |
| `care` | Plays to win without cheats: first frees whoever is stopped (stone, sleep), since that gives a turn back, revives the fallen, heals whoever is under half their HP (by the member with MP to spare, else with an item; the smallest that does it), cures what stops a member, and orders the strongest attacking S-move the Spirit pays for against a boss, or against three enemies and more the strongest that reaches several; else attacks the enemy nearest to falling. It remembers what each member's moves took in the battle: one that took nothing rests for three rounds, and against a boss a spell replaces an attack that takes less (what one member's spell took counts for all), an S-move that takes no more than an attack or under half of a spell is left alone, and items refill the MP of a member whose spells are worth more than their attack. What a move not done yet is worth comes from the game's own damage sum (`battle_move_damage`), and against a boss whoever attacks or does an S-move first turns their weapon, with Y on the wheel, to the colour that hurts the target most of those the party has Moon Stones for. When a member's S-move is a waste, the first to choose still strikes, with a spell or Attack, before the raising and healing. The trace's `colours` and `foresees` lines give what each enemy takes of each colour (in tenths) and what each move should take. `falling` is each member's resistance to instant death (10 is plain, less protects, and makes them harder to raise). Against a boss a member with an S-move strikes with it while someone choosing later can help, it heals whoever the worst hit they took so far would fell (up to 80% of their HP; with two enemies and more, the worst round, all their blows together), since a storm over the whole party otherwise fells those just raised, and keeps the Spirit gauge from filling up: Mt. Kazai's boss casts Steelskin whenever the gauge is full as it chooses, and nothing gets through that, magic included. While that holds, everyone does the dearest move they can pay for, since four standing members refill about 10 a round. A boss's command that takes 45% of a member's full HP or more counts as heavy (what it takes on guard counts a little over twice). If it comes again and again after the same number of rounds, or an earlier try foretold it, whoever it would fell or cost 60% guards in that round, which halves it, and the round before, members are healed up to that if the healing at hand is enough. Once a new enemy has come in after the first round, or for a fallen one (event battle 162), the party aims at the boss alone, from the start when an earlier try's trace showed it (`calls`). Most bosses pick at random instead (the Coliseum's second one did Tackle, 73% to 93% of a member's HP, in rounds 2, 7, 9, 12, 17 and 26): then the party fights on, since guarding in case costs more turns than it saves, except against a hit over the whole party (below). The three stand under Increm (a quarter more attack and defense until they fall), first whoever has an S-move, and a cure that gives back less than 25% of the target's HP is not worth a turn. Where Spirit is short, a spell or an S-move is left alone when it would put off an S-move, another's or the member's own, that does a fifth more for the same Spirit and can be paid for within three rounds; meanwhile whoever saves can heal and raise. A member does Focus when the Spirit it adds (as much as they bring each round, about 3) does more in the party's best S-move than their Attack or spell would: Ramirez wins back 600 HP a round, all that three members' small blows took, while three on Focus and the round's own Spirit pay for Vyse's last S-move (about 2,400 for 21) nearly every round. An S-move that costs more than a round brings waits while its owner is low enough to fall before their turn. Once the Spirit for it is there or comes with the next round, whoever leads with it is given Increm first; Driln (Ramirez, the last battle) takes a quarter of the attack, 38 then 0.45 of its usual damage, and Increm does nothing until it is cured, so the cure comes before Increm and nobody lowered is given any. A strike waits for either once in four rounds at most. A heavy hit that struck several members at once may come again in any round unless it keeps a rhythm (event battle 162's 293, Ramirez's 12:90, each of which felled three in one move). While one threatens, a party of three or four follows a plan of its own (`weather` in battle_driver.c): whoever leads only strengthens themself, strikes with the dear S-move as soon as the Spirit is there, or focuses; with two or fewer standing they raise and heal like the rest; the others raise the fallen, heal the party together whenever that gives back more than a full cure for one, cure and strengthen the leader, use an S-move only when what is left pays for the leader's, and otherwise focus, or guard when the gauge is full or guarding alone would save them. It uses up healing for the whole party (item 242) fast: 40 and more are worth buying. Earlier tries foretell it too (`storm`), and the rounds in which none of them saw it are used for healing and Increm. A boss's boosts and Driln count in what it would take (the trace's `attack` lines). Some bosses announce such a hit: in event battle 17 a harmless Engage came before every Death Waltz (18 of 18 in ten recorded fights), 2,000 to 2,900 HP from each of the four. A move of an enemy's own that struck nobody and that the hit came right after twice, never without it, is its tell (the trace's `told` lines; `tell` in the route, from lost tries). While one is known, `brace` plans the round: whoever the announced hit would fell, with a usual round's losses on top, guards when that saves them; the strongest strikes, or heals the party first when under four fifths; the others raise the fallen, heal the party as soon as that gives back more than a member's worth, and strike. Fina's Lunar Light (all HP back for everyone, the fallen too, for 18 Spirit) is ordered against a boss once 35% of the whole party's HP is gone, before anyone is raised or healed alone (the trace's `renews` lines). Lunar Blessing (200 HP a round for each, about three rounds, 12 Spirit) is only cast with Spirit to spare. A costly S-move waits while its owner's attack is lowered. Driln goes on the boss first, from whoever has most HP to spare, unless it is proof against it or shrugs it off three times. Against an enemy that knows a spell of instant death no S-move waits for Increm, which is only cast when the Spirit pays for both; Risan is not tried on whoever wears what makes it impossible (the Valuan Medallion protects from instant death and from Risan alike). With fewer than 12 healing items left, whoever knows a cure keeps their MP for it. A stretch that is tried again knows what the lost tries saw: `story.py` reads the `heavy` lines of every lost try's trace, whatever label it ran under, and tells the bot which event battle's enemy hits like that, from which round and how often, as a player who lost to it would remember. Forty rounds without the enemies losing HP fail the run ("the enemies lost no HP for 40 rounds"). A boss is an enemy with twice the HP of the strongest member or more, or, in an event battle, one that begins it alone, with twice the HP of the next enemy, or with enemies that have, one or together, at least the HP of the strongest member (event battle 21 has two equals, 66 three). Against a boss, whoever's last attack took nothing focuses instead for three rounds. With one weak enemy left it heals the party first, since the next battle begins with the HP this one ends with. |

**Enemy moves have a denominator.** An enemy's program is 64 steps, each a test or an
assignment ([enemy-scripts.md](enemy-scripts.md)). `battle_enemy_moves` walks it from the first
step both ways at every test, which gives every command it can assign: the `moves` line. What
an enemy was given is read when the round's order is set, because one that guards never takes a
turn. A move the walk reaches can still be out of reach in play, when its test cannot come true.

**Battles on request.** `fight`, `encounters` and `moves` ask through `encounter_request_battle`, the
script command's own way in ([game/random-encounters.md](game/random-encounters.md), "A battle on
demand"), so a map's formations come one after another without walking for them.

**Random battles while exploring.** `explore.py run --encounters` passes `--encounters-from`,
since a card saved in a session with random battles off keeps the flag that turns them off (0x401).
Battles take most of a run's
frames (49,420 of 60,000 at Glacia, for nine), so give one 300,000 or so. The trace's `floor` lines say which encounter zone is underfoot, and whether that flag is set.

**What it did at Glacia** (2026-12-22, map 123 b, from Endymion's card there; the party's levels and spells
are the card's unless the run teaches them):

| Run | Result |
| --- | --- |
| `zone --zone 2 --policy cover` | All 32 formations won in 191,675 frames; three enemy moves of the programs' lists not given (the escape for kinds 68 and 84, 100 for kind 89). |
| `moves`, lineups 0,1,2,3 and 0,1,4,5 | All 36 spells in each, and all 24 S-moves between them, in 48,040 and 43,170 frames. |
| `endure`, Veltarn (event battle 24) | All 3 moves of his program given; beaten in round 29. |
| `explore --encounters` | 19 of 19 battles won in 152,161 frames, exploring again after each. |

No press was missed and no order refused in any of them. The `moves` and `endure` runs, made twice on
one build, gave the same event trace line for line. One `moves` run crashed the game: a party the story never has asked for an attack
effect that is not on the disc (the development notes, "A party the story never has").

**The cheats a run uses** are in its command, and so in its log: `zone` and the explorer keep the party's
HP full (`--invincible`), `endure` holds it at 9999 (`--sturdy-from`), and `moves` also teaches the
lineup every move it can have and keeps the enemies' HP full (`--sparring-from`,
the development notes). The driver itself writes nothing and draws nothing from the game's
random stream, so a run under `--fast` repeats exactly (`battles.py compare`).

## Phase 4: ship battles and saves

The pilot hands every ship battle to the ship battle driver (`src/devtools/ship_driver.c`) and every
save menu to the save driver (`src/devtools/save_driver.c`), with no line needed for a ship battle;
`src/devtools/ship_watch.c` writes the ship battle's lines of the `--trace-events` file
([routes.md](routes.md)). The game's side is `ship_access.h` and `card_access.h`, which only read.

```
tools/bot/ships.py list --disc <extracted disc>            # the ship battles that can be started
tools/bot/ships.py run <start> <number> [--policy win|cover|care] [--full | --no-cheats]
tools/bot/ships.py all <start> [--only N,N...] [--full]    # each of them, one run each
tools/bot/ships.py report <label|run folder>
tools/bot/ships.py compare <run folder A> <run folder B>
```

**Filling the grid.** For each crew member the driver settles an order (the command, the gun, spell,
item or crew member, the round it plays in, and for a gun that runs on its last round), asking the
game's own rules whether it can be given: the gun is free, the Spirit is there, a round is open. Then
it goes to it a press at a time, as the battle driver does (`press.h`): each press is confirmed by
what it changed in the menu, and one unanswered for 20 frames is a `ship missed` line. An order that
cannot be reached is `ship refused`, and the member Focuses. When a member is left with no round
("Please redo the other character's commands"), the one before chooses again and takes another
(`ship redo`).

| Policy (`ships POLICY`) | What each member does |
| --- | --- |
| `win` | The special cannon when its C! round comes, else the dearest main gun the Spirit pays for, then torpedo, then secondary; else Focus, else Guard. What a route gets with no line. |
| `cover` | What nobody has done in the run: each gun, crew command, spell, item, Guard and Focus, once, Focusing while something new waits for Spirit (for at most 12 turns); then `win`. Secondary guns fire as many rounds and torpedoes land as late as the turn allows, and on every other turn a command takes the last round open to it. |
| `care` | Plays to win without cheats, for a story run. It repairs the ship when a turn as bad as the worst so far could sink it, or under half its HP (a second member repairs too when such a turn could still sink it and 15% of its HP is missing); against an enemy that has taken 40% of the ship's HP in a turn and stands more than four turns of its fire, it repairs by spell twice a turn, ahead of the damage, and leaves the kits for an emergency (once a turn has cost the ship's whole HP, or a `broadside` line says two such hits may come, one repair always goes between the first round the enemy can hit in and the turn's last, and so does any repair ordered with the ship near full); while the enemy has silenced the crew it casts nothing, and from then on the turn's first repair is a kit; fires the shot that would sink the enemy before it repairs (when the next hit could sink the ship, only the special cannon in the first round); fires the special cannon in a C! round before anything else but saving the ship; repairs with whoever has nothing to fire while two turns like the worst could sink it; uses a command that stops the enemy's cannon fire, or Guard, in the round the enemy hits hardest in; keeps a boost running when it costs at most half the Spirit; puts what fires nothing in the round the guns can use least (a repair in the first one in a shorter battle, or when one hit could sink the ship; when two could, in the first that is no C! round); and otherwise fires the gun, in the round, that does the most damage by the game's own formula (the round's damage figures, the bars on range, the ship's defence and evasion). At low HP it keeps the Spirit for the next repair. With ten repair kits in the hold and more, kits go before repair spells, and before Focus while a quarter of the HP is missing; the last member's order is a kit in the turn's last round when another turn like the worst could sink the ship after this one (two, with an enemy of more than twice its HP), since a kit ordered once the ship is low can come after the enemy's shot; and once a shot would end the battle, it waits up to three turns while kits bring the ship over 75%, when no two hits could sink it, since the next battle can follow at once with the HP this one ends with (531 after 530, which is the game's own). Won against Yeligar (535, session 40) at the first try, in 8 turns, where `win` had lost in 7 (2026-12-26). |

**Starting one.** `ship N` asks for the battle's script (`me5NNa.sct`) with the call a script's own warp
makes, from wherever the save stands, and plays until the field is back or no other phase follows. A
battle whose map (`field/a5NNa.mld`) is not on the disc cannot start; `ships.py list` names them. The
choices between phases take the route's `choose` lines, or each answer in turn.

**Saving.** `save FILE` saves to a file of the menu's page. The menu reports a save and a cancel alike
when it closes, so the driver counts a save only when the menu reaches its "Saving completed" state
after a write; a card it cannot use, or a write that fails, fails the run. A save menu with no `save`
line ahead is left without saving, and logged.

**The cheats a run uses**: `ships.py` plays under `--easy-battles` (the enemy's ship falls to the first
hit), or with `--full` under `--invincible` (the party's HP and Spirit stay full and the battle runs
its length). Its report has a column for it.

**What it did** (2026-12-24, on the Mac, from saves of session 35 and earlier ones):

| Run | Result |
| --- | --- |
| Every ship battle a jump can start, `--easy-battles` (`ships.py all`) | 66 started, 62 played to their end, no press missed or refused. 504, 510, 570 and 571 crash: only the disc's test menu names them, and each lacks a file it needs. |
| At full length, `--invincible` (`--full`) | 501, 506, 527, 530, 537, 538, 545 and 547 to their end, the longest (Zelos, 547) in 46 turns; cannons, 15 spells, items, ship items, Guard, Focus and a crew command played. The first try crashed 506, 530, 545 and 547 on a sound bank that a crew command or an item asks for, its name swapped as words. |
| 500 (Blackbeard), `--full` | From a save with three aboard the Little Jack: won in 4 turns. From one with a crew of four it crashes, which play cannot reach. |
| 506 twice | The same events, line for line. |
| The replay suite's `opening`, `shop`, `s35-sail`, `s35` and `s37`, on 97ae480e and on main at 8483cfa6 | The same, all five. |
| Session 35's route, whole (`extract.py`, then `--pilot` with `--save-anywhere --easy-battles --no-encounters`) | To its end in 80,076 frames: 2,115 goals, none failed; five saves, ship battles 524 and 525, two battles, a ladder up and down, the ship parts shop, the same maps and story digests as the session's own replay. Four tries: the world map's save, its shortcut and the ladder stopped the first three. |

## Healing between fights

Under `healing PERCENT`, or at a `heal` line, the pilot opens the field menu and the healing driver
(`src/devtools/heal_driver.c`, on the view in `field_menu_access.h`) brings the party near full, as a
player would before a boss. Each frame it works out the cure that gives back the most HP now, a spell
for one member or for all, or an item, and presses one step towards it in the menu as it stands, or B
from a screen that is not on the way. Presses are confirmed as in the other menus (`press.h`). Every
spell costs its caster 1 MP in the field menu, whatever its price in battle, so magic comes first while
the caster keeps half their MP, then items, then the rest of the magic. A member under 60% of their MP then
gets MP items up to 80% (1 MP is worth 1,000 HP to someone with Sacres). It does not cure poison and
the like. Its first use (session 36's save, map 121 c, 2026-12-26) brought four hurt members
from 34% at the worst to 92% or more with five spells in 415 frames, no press missed; the item list is not
played yet. The trace has a `heal` line for each cure and a `healed` line for the visit; where the
menu will not open, it says so in the log and the route goes on.

A `repair PERCENT` line does the same for the ship: ship items from the item screen's last tab, the largest that
wastes nothing first, until the ship is not under PERCENT (90). The game offers the ship as a target with Vyse in the lead and
a ship of the party's own that isn't a small one (`field_menu_ship_target_available`). Damage stays on the ship from
one battle to the next: in the New Game+ playthrough of 2026-12-29 it went into S547 (Zelos) with 13,270 of 36,000 HP left from
the battles before, which cost its first turn. The trace has a `repair` line for each item and a `repaired` line.

A `fit ITEM PLACE` line puts a cannon (places 1 to 4) or a ship accessory (1 to 3) the party already owns in that place of
the ship, from the ship's own page of the menu, and a run of such lines is done in one visit. The route names the parts: which
gun belongs where depends on what a round's spirit can pay for, which the driver doesn't judge. S547 was lost that
day for want of it: four Prototype Cannons (attack 100) took 110,000 of Zelos's 240,000 HP in 18 turns, until all 30
Complete Kits were gone, with a Moon Cannon (500) and an X Cannon (400) unused in the bag. The trace has a `fit` line for each part and an
`equipped` line for the visit; a part the page doesn't offer for that place ends the run with the reason. Both were
played on the Mac that day from the save before Ramirez: seven parts in 550 frames, then three Deluxe Kits from 36% to 100%, no press missed.

## Dressing the party

Under `equipping 1`, or at an `equip` line, the same driver first puts on better gear from the bag. The
story takes a member's armor and accessory when they leave, and they come back without; in New Game+
they even join for the first time without, because the mode copies the finished save's empty places. A
player dresses them by hand, and a bot that does not loses bosses for it (Drachma, at the Coliseum).
The rule is small: a weapon with more attack, an armor with more defense and magic defense together,
and for an empty accessory place the one with the most of both. An accessory already worn stays, since
many are worn for something else, unless it gives no protection from instant death and one in the bag
does (Valuan Medallion, Silvite Ring): Ramirez's Eternum fells anyone without, whatever their HP. `equip ITEM` names
the accessory for the enemy ahead, as a player reading the colours of its blows would choose it, and it
goes before those rules until `equip 0`. Nothing is taken from another member. A weapon keeps the Moon Stone it
is on. The trace has an `equip` line for each piece (item, party slot, what it replaces) and an
`equipped` line for the visit. Its first use (New Game+ before the Coliseum, 2026-12-26) put on seven
pieces in about 1,000 frames, no press missed: Drachma, bare before, went from 226 to 355 defense, and
the bag's lists came out as they went in.

## Feeding Moonberries

S-moves are bought with Moonberries, on the S-move page of the field menu: each member learns their next one
once they have had enough. The bot played New Game+ as far as the Banes in Soltis with every member on the
S-move they join with and 25 Moonberries in the bag (found 2026-12-27 when the Banes beat it). Under
`feeding 1` (story runs have it), or at a `feed` line, the same driver feeds them, one S-move at a time. It
weighs every way to share out the whole bag by what each member's best attacking S-move would add to their
Attack (their own attack or Will, the move's power, and less for one that costs more than the 12 Spirit a
round brings). Vyse, Aika and Fina count for half as much again as members who come and go, and Drachma gets
none. Moves that do not attack are not bought for themselves: a route asks for one with `feed CHARACTER MOVE`, and for
an attack worth saving up for, since the Moonberries are then kept until there are enough. The trace has a `feed` line for each (how many,
party slot, the S-move they are for) and a `fed` line for the visit. Played on 2026-12-27 from a save in
Soltis: 22 of 25 fed, 9 to Vyse for his last S-move, 10 to Aika, 2 to Fina and 1 to Gilder, no press missed.
The version before it bought the cheapest gain each time and left Vyse with none.

## Shopping

`buy ITEM COUNT [PLACE]` buys from a merchant until the bag holds COUNT of ITEM. The lines before it open the
shop, since a merchant is a script like any other: `interact`, then the `choose` that says buy. Lines for
the same counter follow one another, and after the last the bot leaves the shop; where the merchant then
asks again, a `choose` answers.

    interact ID X Z H
    choose 0            # buy and sell
    buy 241 20
    buy 249 10
    choose 2            # leave

The shop driver (`src/devtools/shop_driver.c`, reading `shop_access.h`) picks the item by its page and
row and the amount in tens and ones, each press confirmed. A bag that already holds enough buys nothing,
and too little gold buys what it can, with a warning. Goods the counter does not have fail the run. Gear
and ship parts can be bought too; the shop's "equip it now?" is declined, because `equip` does that for the
party. B does not leave that screen, only A on its last row, which is one up from the first. A ship part goes
on there when the line names its place, `buy 409 2 1` (1 to 4 for a cannon, 1 to 3 for an accessory), and the
run fails if it is not in that place afterwards. `sell ITEM COUNT` sells until the bag holds COUNT, one of the
bag's five kinds at a time as the shop shows them, and keeps what is worn or fitted. The trace has a
`bought ITEM COUNT` or `sold ITEM COUNT` line, then `gold BEFORE to AFTER`, and `fitted ITEM in PLACE for OLD`. Selling and fitting were first
played on 2026-12-29, on the Mac, no press missed: two cannons and an accessory bought and fitted, the old cannons
sold, and one item bought and sold again in one visit. Its first use (New Game+, Valua's Lower City by day, map 5 a, 2026-12-26) bought
5 of item 241 and 12 of 249 in one visit, no press missed. The way there: door 4001 from (-199, 203)
facing 32768, then the item merchant's counter, `interact 4401 -227 164 32768`. A visit can hold any
number of `buy` lines.

## Walking upside down

The stick turns the player the usual way round except while event flag 0x423 is set: then the game negates
its x for walking (`player_stick_move_pitched`), as in the Great Silver Shrine (map 28 a), where the
picture is turned over with the player. The autopilot reads the flag (`skies_sense_stick_mirrored`) and
learns its angle afresh when it changes.

## New Game+: the story without cheats

`tools/bot/story.py` plays the story a recorded session at a time ([new-game-plus.md](new-game-plus.md)
is the mode). `learn` replays a session's pad with the event trace and makes its route; `run` and
`chain` follow the routes from the saves the sessions began with, fighting every battle under
`battles care` with no cheat, random battles on with `--encounters`. A lost battle ends a stretch; `chain`
tries it again a few frames later, which draws other random numbers. A route gets hints from the traces of
earlier lost tries (`calls`, `storm`, `heavy` and `tell` lines); `--no-lessons` leaves them out, as for a player's first try.

```
tools/bot/ngplus.py tag <middle.gci> <soltis.gci> <out.gci>     # the end-of-story party in an earlier save
tools/bot/ngplus.py purse <save.gci> <out.gci> --gold N --items <plain.gci>  # a rich save made ordinary
tools/bot/story.py learn 36 38
tools/bot/story.py run 36 --end <soltis.gci> [--encounters]
tools/bot/story.py chain 35 36 37 --end <soltis.gci>
tools/bot/story.py pack <out.zip> 35 36 37 --end <soltis.gci>    # to play them on another computer
tools/bot/battles.py fight <save.gci> <number> <stage> --event  # one boss
tools/bot/battles.py zone <save.gci> --policy care --no-cheats
```

What it has played so far, battle by battle: [new-game-plus.md](new-game-plus.md), "The story, by the bot".
On a Windows PC: [bot-windows.md](bot-windows.md).
