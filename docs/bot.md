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
8. boarding the ship (`M04444`), which ends the run: flying is a later phase.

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
to four times. A shop or save menu gets B after 600 frames; 9,000 frames without free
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
