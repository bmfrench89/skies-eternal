# Routes and the pilot

A play session replayed from its pad (`--replay-pad`) puts every input at the frame it
was pressed, so anything that moves timing by a frame (an option that changes pace, a
start from a save, a fix, random battles) leaves the replay off the session's path. A
**route** keeps what the player decided instead (where they walked, what they used,
which exit they took, which answer they gave) and the **pilot** (`--route`,
`src/devtools/pilot.c`) carries it out by reading the game's state every frame. It is a
regression-testing tool: a route survives timing changes a pad does not, and a pilot run
under `--fast` repeats exactly, so `--record-pad` on it gives a fresh pad for that build.

The replay suite's exact check stays on pads: a pilot adapts, so it would hide the
one-frame change that suite is there to catch. The design and its later phases (ship
battles, saves, menus, the whole playthrough) are in the design document "Waypoint-driven
playthroughs" (2026-12-07).

## Recording what happened: --trace-events

`--trace-events <file>` (`src/devtools/events.c`) writes a line for each thing that
happened in the game, with its frame. `tools/run/play.sh` records it with every session
as `eventsN.txt`. For a session recorded before that, replay it once with the flag (on a
build that still follows the recording):

```bash
build/macos-release/skies-eternal --disc <disc> --fast --replay-pad pad35.txt --cheat cheat35.txt \
    $(cat args35.txt) --card-dir <a copy of card35> --trace-events events35.txt \
    --trace-pos replay-pos35.txt --frames 30000
```

| Line | When |
| --- | --- |
| `mode N` | The main mode changed (`lbl_803475CC`: 3 title, 6 field, 7 battle, 9 credits). |
| `map N R L` | The route changed: its number, the word at +4 (0x63 the world map, 500 and up a ship battle) and its letter (`lbl_80311AC0`). |
| `digest HEX` | With each `map`: the story state's digest (the event flags without the noisy words, and without flags 0x401, the random-battles-off bit `--no-encounters` sets, 0x716, which some battles leave set until the next area, and 0x742, a pulse of a few frames as the game hands control back; `digest_left_out` in `events.c` lists them with their evidence). |
| `control free\|held\|frozen X Y Z H` | The player gained or lost free control (`lbl_803473EC`; frozen: the scheduler's limit `lbl_803477F4`), and where they stood. |
| `entry N X Y Z H` | The player started the area script's entry `M<N>`: an object's A press, an exit volume or a route marker (`script_entry_select_number`). |
| `ask HASH TEXT`, `answer N` | A choice was posted (its text's hash and first line), and answered with option N (0 the first). |
| `message open\|page\|choice N\|close` | The dialog window opened, waits on a page for the confirm button, offers N options, or closed. |
| `battle A B C D`, `phase N` | A script asked for a battle; in a battle, the phase changed (8 is the game over). |
| `fight E F S start M`, `fight won\|lost\|ran\|left N` | A battle's phases began: event battle E (-1 for none), formation F, stage S, start mode M (0 the enemies strike first, 1 normal, 2 the party does); and how it ended, in round N. |
| `member S K HP NAME`, `enemy S K HP NAME`, `down S`, `hp S HP` | A combatant is in slot S (0 to 3 the party, 4 to 11 the enemies; K the character or enemy kind), from the start or called in; it fell; its HP changed over an action. |
| `told K ID MOVE N` | Enemy kind K's heavy hit ID over several members came right after its harmless move MOVE, for the Nth time in this battle. |
| `moves S N...`, `unseen K N...` | What the program of the enemy in slot S can assign, by the program's own numbers (500 on a spell, 550 the attack, 551 the guard, 552 the escape, below 500 an action of its own); at the end, those no enemy of kind K was given. |
| `round N`, `means SPIRIT MP0 MP1 MP2 MP3`, `command S KIND ID TARGET`, `turn S KIND ID TARGET NAME` | The round's order is set, with the party's Spirit and MP and every slot's command (kinds in `battle_access.h`); a slot acts, with its move's name. |
| `policy P`, `missed ...`, `refused ...`, `quiet ...`, `driver ...`, `zone ...`, `hopeless HP` | The battle driver ([bot.md](bot.md), "Phase 3"): its policy, a press no menu answered, an order the menu would not take, a battle with nothing happening for 1,200 frames, its totals, a zone's count of formations, and the enemies' HP together when `care` gives a battle up. |
| `wait press` | The game began waiting for the confirm button outside the dialog window (the discovery card, `script_cmd_hakken`). |
| `floor Z [off]` | On foot, the encounter zone of the floor underfoot changed (1 to 8, 0 for none), or the flag that turns random battles off did (`off`; a card saved with them off has it set). |
| `save menu L`, `save done N` | The card menu opened to save; it finished (1 closed, whether it saved or not; 2 cancelled). |
| `saved FILE`, `save missed ...` | The save driver saw the menu write that file; a press the menu did not answer. |
| `bought ITEM COUNT`, `sold ITEM COUNT`, `gold BEFORE to AFTER`, `fitted ITEM in PLACE for OLD`, `shop missed ...` | The shop driver is done with a `buy` or `sell` line: how many, the gold, and what the ship has in the place a `buy` named; a press the shop did not answer. |
| `shipfight ROUTE LETTER`, `shipfight won\|lost\|ran\|ended\|left TURNS` | A ship battle was set up; how it ended (`ended`: by its script; `left`: the scene went on without a result). |
| `ship SIDE ID HP MAX NAME`, `shiphp SIDE HP` | A ship is there (side 0 the party's, 1 the enemy's); its HP changed. |
| `shipturn N SPIRIT MAX`, `shipcard SIDE ROUND KIND WHO UNIT ID LAST`, `shipround N` | A turn was dealt, with the crew's Spirit; each card of it (KIND: 0 run, 1 ship item, 2 item, 3 guard, 4 cannon, 5 magic, 6 focus, 7 crew); a round has played. |
| `shiprow ROUND OURS THEIRS OURBARS THEIRBARS` | Under the ship policy `care`, before the crew choose: each round's damage figures for the party's and the enemy's shots (tenths) and what cannot reach (2 main guns, 1 secondary; torpedoes and special cannons always do). |
| `ships P`, `ship asked ...`, `ship missed ...`, `ship refused ...`, `ship redo M`, `ship quiet ...`, `ship driver ...` | The ship battle driver ([bot.md](bot.md), "Phase 4"): its policy, a battle asked for, a press no menu answered, an order the menu would not take, a member choosing again, 1,800 frames with nothing happening, its totals. |
| `player ship\|foot` | The player became the ship (flown, on the world map or in a sky dungeon such as the Dark Rift, route 122) or went on foot (`player_ship_task` publishes the ship's actor). |
| `act ground\|ladder\|rope\|bars X Y Z H` | The player's action state changed class (+0x170: 5 to 9 a ladder, 10 to 14 a rope, 15 to 20 bars). |
| `jump X Y Z` | The player moved more than 50 units in a frame with the route unchanged (a warp inside one route). |
| `flag +N`, `flag -N` | Event flag N (the bit array `lbl_80310B3C`) was set or cleared. More than 64 at once (a load) is one `flags loaded DIGEST` line; a word that changes 200 times is a counter, logged once as `flagword OFFSET noisy` and left out after. |

The game calls in four places, each marked `skies: --trace-events`:
`script_entry_select_number`, `script_cmd_message_payload` (the choice and its answer),
`script_cmd_request_battle` and `card_menu_open_to_save`; and two keep a pointer the
frame boundary cannot see otherwise: `message_window_task_step` the dialog window's block
(the draw clears `lbl_80346E60` every frame) and `player_ship_task` the ship's actor. The
rest is read at each frame boundary.

## Turning a session into a route: extract.py

```bash
tools/routes/extract.py --events events35.txt --pad pad35.txt --pos pos35.txt \
    [--replay-pos replay-pos35.txt] [--saves save|skip|clip] [--save-file N] > s35.route
```

It splits the session by the game's state (title, free control on foot or in the sky,
held, battle, ship battle) and writes:

- `walk X Z` at the corners the player turned while walking (RDP line simplification, 3
  units, a point at least every 40), and `sail X Z Y` while flying the ship (30 units):
  on the world map and in a sky dungeon (the `player` lines; an older events file knows
  only the world map);
- at the end of each stretch of free control, why it ended: an A press and an entry is
  `interact` (`land` when flying), an entry with no press is `exit`, control taken
  with the stick pushed and no entry is `reach`, a Start press is a menu (left out);
- `climb SX SY H` where the action state left the ground, with the stick the session
  held most while climbing (the A that took the ladder is the line's own, with no `interact`);
- `exit ID X Z H` where the player warped inside one map (a `jump`: a passage to
  another part of it, the Dark Rift's tunnels), at the last place before it, with the
  entry the far side started or 0;
- `choose N` for each answer;
- `map N L` wherever the route changed, which the pilot waits on;
- `clip A B` for the title screen and the load (the session's own keys up to the first
  frame in the field), and for each save menu with `--saves clip`;
- `interact` and `save N` for each save point (N from `--save-file`, 0 the first), only `save N`
  for a save from the world map's menu (run the route with `--save-anywhere`), or nothing with
  `--saves skip`;
- for a ship battle a comment, its answers and the map after it (the pilot's driver plays it), or
  `stop shipbattle` at the first with `--stop-at-ship-battle`.

With `--replay-pos`, the events came from a replay: the route stops at the first frame
where the replay's position parts from the recording's, since the events after it are
not the session's.

## Following a route: --route

```bash
build/macos-release/skies-eternal --disc <disc> --fast --easy-battles --no-encounters \
    --cheat cheat35.txt --card-dir <a copy of card35> --route s35.route --route-log s35-log.txt
```

The pilot drives controller 1 (as `--autopilot` does, through the pad read). Each frame:

- **Reflexes**, with no route line: in a battle, A every 20 frames (run with
  `--easy-battles`; a game over, phase 8, fails the run); a choice on screen takes the next
  `choose`; a page waiting for the confirm button, or the game waiting for it outside the dialog (the
  discovery card), gets A; after a battle, until control
  comes back, A every 20 frames for the results; a ship battle's command menu and the save menu, their
  drivers' presses ([bot.md](bot.md), "Phase 4"; the party's ship sunk fails the run); a menu a choice
  opened (a shop), B once 600 frames have passed; any other time without free control (a
  scene, a fade, a load), nothing.
- **Goals**, one at a time and only with free control (main mode 6, no-control flag
  clear, the scheduler not frozen, no dialog window, a player actor in place).

| Goal | Does | Done when |
| --- | --- | --- |
| `pad FILE` | The session's pad, for `clip`. | (read at start) |
| `clip A B` | Plays the pad's frames A to B from now, with the reflexes off. | B - A frames later |
| `map N L` | Waits, reflexes on. Straight after a `sail`, a ship that has come to rest with free control flies on the way the last two points lead, 120 frames at a time, up to three times: a session can have coasted into the exit. | The route is number N, letter L (`-` none) |
| `walk X Z [R [Y]]` | Steers there (the autopilot's camera learning). Rejoins at a later walk point already within reach (after a battle, or where the game carried the player). With Y, for a map with floors above each other, only the floor at that height counts, for the rejoining too, and a planned way leads there however far round. Within 15 of the point, after 40 units walked without getting nearer, it stops and learns the camera again by taps, up to twice. | Within R (8), and within 8 of Y when given |
| `interact ID X Z H` | Walks to the spot (3 units), faces heading H, presses A while walking in, four times. | Entry ID starts |
| `exit ID X Z H` | Walks (or, as the ship, flies) to the spot, then on the way H faces for 120 frames. | Entry ID starts, the map changes, or the player warps inside the map (a `jump`) |
| `reach X Z H [FRAMES]` | As `exit`, for a trigger with no entry. With FRAMES it goes on pushing at the spot that long, for a moving platform that picks the player up when it comes round: give it two laps. | The game takes control near the spot; or 60 frames there (or FRAMES) with nothing (a warning) |
| `climb SX SY H` | Unless already climbing, faces H and presses A while walking in; then holds the stick at SX, SY. Eight presses that did not get on are tried again from where the climb began and from 8 units before it. | Back on the ground |
| `choose N` | Read by the choice reflex: DOWN until the cursor rests on N, then A. Waits 60 free frames for its choice (an entry's script can leave a frame of free control before its dialog); one no choice took is logged `unused`. | |
| `sail X Z [Y]` | Flies the ship (the autopilot's `sailto`). 8 units or more off Y, there in X and Z or blocked short of it, it flies a tight circle with R or L held to the altitude first (the Dark Rift's ship changes altitude only while it flies). Near Y and standing still against rising ground, it tries 15 higher at a time, up to 60. Blocked, it fails after 1,800 frames, or after 3,600 of free control when battles keep coming. | Within 40, at altitude Y (or there, the altitude stuck for 30 frames, logged) |
| `land ID X Z Y H` | Flies to the spot at altitude Y (20 units), turns to H, A every 20 frames; when nothing starts, comes again within 10 and 5, creeping on the way H faces on alternate tries (some "landings" are volumes flown into). | Entry ID starts, or the map changes |
| `stop [shipbattle]` | The route is done; with `shipbattle`, once the route word reaches 500. The game ends with status 0. | |
| `explore FRAMES [FROM]` | The explorer ([bot.md](bot.md)): takes targets from the loaded map's own data, walks to each and starts it; one that fails is logged in `--explore-log` and does not fail the run. Until frame FROM, and then until the field comes on a map other than the title's (map 299, which is in the field mode too), the pad is `--press`'s (a load route). | FRAMES frames after it began, or the map has nothing left |

| `from FRAME` | Leaves the pad to `--press` until that frame and a map other than the title's: a route that starts from a save. | |
| `battles POLICY` | From here on the battle driver ([bot.md](bot.md), "Phase 3") gives the party's commands: `win`, `cover`, `endure`, `queue` or `care`. Without it, battles are A every 20 frames. | at once |
| `heavy EVENT ENEMY FIRST GAP PERCENT` | What a lost try taught `battles care`: in event battle EVENT that kind of enemy hits for PERCENT of a member's full HP in round FIRST, and every GAP rounds after it (0: only then), so they guard from the start ([bot.md](bot.md)). `story.py` writes these. | (read at start) |
| `storm EVENT ENEMY PERCENT [FIRST AGAIN]` | And that this enemy has a hit over several members at once that took up to PERCENT of somebody's full HP and may come in any round, except between rounds FIRST and AGAIN, when no try saw it. `story.py` writes these. | (read at start) |
| `tell EVENT MOVE PERCENT` | And that an enemy's own move MOVE, which strikes nobody, announces a hit over several members in its next turn that took up to PERCENT of somebody's full HP. `story.py` writes these. | (read at start) |
| `broadside ROUTE PERCENT BELOW` | What a lost try taught `ships care`: in ship battle ROUTE (547) one hit takes PERCENT of the ship's full HP, in turns that begin with the enemy at or under BELOW per cent of its own, and two may come in a turn. `story.py` writes these. | (read at start) |
| `calls EVENT` | An earlier try taught that the boss of event battle EVENT calls for help: `battles care` aims at it alone from the start. `story.py` writes these. | (read at start) |
| `order SLOT KIND [ID [TARGET]]` | A turn for a member under `battles queue`: `focus`, `magic`, `smove`, `attack`, `guard`, `item` or `special`, the id (0x for hex) and the slot to aim at. | (read at start) |
| `fight N STAGE [event]` | Asks the game for formation N of the map at a battle stage (with `event`, event battle N of `epevent.evp`), as a script does, and fights it. | Control is back |
| `encounters [ZONE]` | Fights every formation of an encounter zone, or of the map's eight, one after another. | All are fought |
| `ships POLICY` | How the ship battle driver plays from here on: `win` (also without a line), `cover` or `care`. | at once |
| `ship N [L]` | Starts ship battle N (500 up) as a script's warp does, `field/meNNNL.sct` with L `a` unless given, and plays it. A choice with no `choose` ahead takes each answer in turn. | Its battle has ended and control is back in the field, or no other phase came in 3,600 frames |
| `save FILE` | Saves to a file of the save menu's page (0 the first). The line before opens the menu (a save point's `interact`); with none open, L + R + Z does (`--save-anywhere`). | The save is written and the menu closed |
| `heal [PERCENT]` | Heals the party from the field menu, a spell or an item at a time ([bot.md](bot.md), "Healing between fights"). | Nobody is under PERCENT (90) of full HP, or nothing is left to heal with |
| `repair [PERCENT]` | Uses ship items on the ship from the field menu, one that wastes nothing first; for before a ship battle ([bot.md](bot.md), "Healing between fights"). | The ship is not under PERCENT (90) of its full HP, or no ship item is left that repairs it |
| `fit ITEM PLACE` | Puts a cannon (PLACE 1 to 4) or a ship accessory (1 to 3) the party owns in that place of the ship, from the field menu; several lines in a row are one visit ([bot.md](bot.md), "Healing between fights"). | The part is in that place; fails when the menu doesn't offer it there |
| `healing PERCENT` | From here on, heals like that (to 90) whenever control has been free for 30 frames on foot with somebody under PERCENT, then goes on with the goal in hand; 0 stops it. | at once |
| `equip` | Dresses the party from the field menu: a weapon or armor stronger than the one worn, and an accessory for whoever has none ([bot.md](bot.md), "Dressing the party"). | The bag holds nothing better |
| `equip ITEM` | As `equip`, and that accessory goes on whoever can wear it, whatever they wore, and stays on from here (a route that starts from a later save needs the line again). `equip 0` lets it go. | The bag holds nothing better |
| `equipping 1` | From here on, dresses the party like that whenever `healing` could heal it, before any cure; `equipping 0` stops it. | at once |
| `feed` | Feeds the Moonberries in the bag from the field menu, to whoever gets the strongest attacking S-move for them ([bot.md](bot.md), "Feeding Moonberries"). | They buy no stronger one |
| `feed CHARACTER MOVE` | As `feed`, but first for that character's S-move (0 Vyse, 1 Aika, 2 Fina; the move by its magic table number), attack or not. With too few in the bag it feeds nobody and keeps them, from here on, `feeding 1` too; `feed 0 0` lets it go. | As `feed`, or the bag holds too few |
| `feeding 1` | From here on, feeds like that whenever `healing` could heal the party; `feeding 0` stops it. | at once |
| `buy ITEM COUNT [PLACE]` | Buys ITEM in the shop the lines before opened (`interact`, `choose`), until the bag holds COUNT, then leaves ([bot.md](bot.md), "Shopping"). With PLACE, a ship part just bought is fitted there: 1 to 4 for a cannon, 1 to 3 for an accessory. | The shop is closed; at once when another `buy` or `sell` follows |
| `sell ITEM COUNT` | Sells ITEM there until the bag holds COUNT, but nothing that is worn or fitted. | As `buy` |
| `moves N STAGE` | Fights formation N until every spell and S-move the lineup knows has been done (`battles cover`). | None is left |

A goal that gets no closer for 90 frames of free control climbs a fixed ladder: a walk
plans its way on the game's collision (`navigate.c`, as `walkto`); an `interact`, `exit`
or `reach` that started nothing backs off 12 units and comes again, twice. A planned
way that gets no nearer to the point for 90 frames, because it leads away first, is given up; a walk with a height
follows it to the end, and plans up to three. A walk point
still out of reach is skipped when the next goal is a walk too (at most two in a row,
logged `skipped`); anything else fails. A failure logs the frame, line, goal, position
and map (`FAILED at line ...`), captures the next frame into `--capture-dir` (default
`captures/`), and ends the game with status 3. No goal is skipped without a log line.

`--route-log <file>` (default `route-log.txt`) gets a line per goal: `frame index line
kind result x z digest`, the result being `done`, `passed` (rejoined past it), `skipped`,
`unused` or `FAILED`, and the digest the story state's. The frame and position are where
the goal ended; the digest is taken once control has been free for 45 frames in a row
since then (the count starts again whenever control is taken), or as the player starts the
next script entry (before it runs), or as the run ends. The game sets an entry's flags a
frame after the entry starts and toggles 0x43f, 0x740 and 0x742 for about 38 frames after
a battle hands control back, and the next entry's flags are the next goal's business.
The pilot does not wait for it. Two runs of a route compare goal by
goal: the same digest at every goal, some frames apart, is a pass that a frame-by-frame
check cannot give.
