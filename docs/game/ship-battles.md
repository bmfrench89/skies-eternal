# Ship battles

How a ship battle works, from the first one (the Blackbeard, Baltor's ship, 2026-10-09,
the port replaying Endymion's save) and the decomp. The battle's start and first menu
are compared with Dolphin from the same card (2026-10-10).

## Starting one

A ship battle is a route: the route id at `lbl_80311AC0 + 4` is 500 or more (the first
battle is 500). fn_8012A634 resets the scene for it and calls fn_8015C6C8, whose
fn_801453D0 allocates the 0xAB4-byte ship-battle table `lbl_8034727C` (retail layout,
`src/game/include/ship_table.h`). The table points at the two hulls: +0x20 the party's ship
(the party record `lbl_803063F0` + 0x238), +0x24 the enemy's. A hull's current value is
its s32 +0x18 and its maximum +0x14.

Each ship is a task (fn_8014E0E4, "shp") that follows a route, banks and pitches toward
its next point. Its actor's aux block (+0x1E4, 0x88 bytes) holds the partner ship's
task (+0x10) and two 0x1C-byte channels from +0x14, which the cannon effects read.

## The ship

The ship's stats come from five presets in `lbl_802D6740` (0x64 bytes each: name,
base HP at +0x14, base stats, the weapon ids at +0x30, HP rate at +0x48). Little Jack
(preset 1) starts with three Main Cannons (id 0x190) and a Standard Cannon (0x191),
which fn_8021BAEC copies into the ship state's weapon slots
(`lbl_8030B7F4 + 0x1568 + 0x18`). Its maximum HP is the base plus the level times the
rate (fn_8021ADA0): 10000 at the start.

## A turn

The screen shows the crew's spirit top left ("2/25" at the start of the first battle),
the turn grid (a row per crew member, a column per phase, a "C!" column when a special
cannon can fire), the crew member choosing, and the ship's HP. Each crew member picks
a command from the ring (Attack, Magic, Focus, ...); the ring remembers each crew
member's last command. Attack opens the weapon list; each weapon can be picked once per
turn and costs spirit (a Main Cannon costs 4), so a weapon already taken or one the
crew can't afford is greyed. Focus builds spirit. The spirit is the party record's s16
at +0x08 (maximum +0x06), and the menu's record `lbl_80306738` holds the spirit already
committed this turn at +0x16.

When every phase has a command, the turn plays out: each phase's shots and the enemy's
fire. The HP the screen shows is each ship's crew entry value (`lbl_80308EF8`, one per
ship, matched by the ship's actor id: 0 for Little Jack, 9000 for the Blackbeard); the
crew entries start at 1000 (fn_80129814) and take the ships' real HP (fn_8012A39C).
fn_80159F28 subtracts each hit (the side entry's +0x0C) from it, and at 0 clears the
hull word (+0x18 of the side record) too. fn_8014419C moves the hulls and the spirit by
each slot's score. The first battle's first turn ends with Drachma explaining the "C!"
column.

## Under the grid: cards, rounds and bars

Read from the code and the decomp's notes on 2026-11-15, for the
ship combat concepts. None of it has been watched
in a run yet, and the game-facing names are inferred from which table each thing reads.

**A turn is authored by the battle's script.** The script publishes turn templates
(the "routes" above) of up to four rounds; fn_80148954 refuses a fifth. A round's
record holds its length in frames, and fn_8015C4D8 copies the rest into the round's row
of the battle table as a turn starts: a damage factor for each side (row +0x36 and
+0x38) and the enemy's placed action. fn_80148790 is the script's call that places that
action: attack, special, focus or guard, with a mode and a span of rounds. A rule table
per enemy (fn_80145844) picks between variants by a hull percentage, the party's level,
a random roll and how many are attacking.

**The enemy's plays come from a rule file.** Each ship-battle route has one,
`field/r%03d%c.tec` (r530a.tec for Vigoro's Draco), loaded by fn_8015C644 into
`lbl_80347048`: a row of four 0x14-byte rules per turn, one per round, then {-2, -2}.
A rule tests something (kind -1 always, 0 or 1 a hull at most a percentage, 2 the
party's level, 3 a random roll, 4 to 9 the cards played) and gives a play for pass and
for fail: {kind (0 cannon, 1 magic, 2 focus, 3 guard), the enemy ship's weapon unit, a
skill, rounds ahead}. fn_80145844 picks the play and fn_80143734 turns it into the enemy's
card, taking the cannon's timing from the weapon unit's +0x74 byte. Draco's first turn:
round 1 a cannon from unit 3 (Draco Cannon), round 2 unit 2, round 3 guard, round 4 unit
1. The port read this file byte-swapped until 2026-11-17 (the development notes, "Disc
data"). Each test
is tabled in the enemy scripts design, which proposes
converting the rule files to Lua.

**One card per side per round.** A command becomes a card in its round's row, and
fn_80143928 commits the party's by kind:

| Kind | What it is | Evidence |
| --- | --- | --- |
| 0 | Run | A roll (fn_80145D84): 80, plus the party ship's +0x24, minus the enemy's, against a random 0 to 99. A failed roll turns the rest of the turn's cards into kind 3. |
| 3 | Guard | The target's kind 3 is what fn_80146BF4 tests before its last multiplier. |
| 4 | A cannon | Reads the ship's five 0x22-byte weapon entries (from +0x76 of the ship's record); a shot of sub-kind 0 or 3 adds the crew member's bonus (`lbl_8030B4D4` + 0x48) (fn_80146828). |
| 5 | Magic | Reads the on-foot spell table `lbl_802C4BF0`, charges its Spirit cost and takes one from the crew member's counter. |
| 6 | Focus | Adds twice the crew member's `lbl_8030B4D4` + 0x06, up to the limit. |
| 1 | A ship item | Ids from 0x1E0, from the ship's 30 item slots; a roll decides whether one is used up. |
| 2 | A party item | Ids from 0xF0, from the party's 80 item slots. |
| 7 | A crew command | Reads `lbl_802D8E64`, charges its cost and sets bit `1 << id` in the ship's +0x5C, so each works once per battle. |

**The four cannons are four timings.** A cannon card's sub-kind (+0x05) says when it
scores: 0 in its own round, 1 in every round from its own to a last one, 2 in one later
round, 3 in its own round. By the timing these are the main cannons, the secondary
cannons, the torpedoes and the special cannon.

**Range is a bar on the round.** Each round's record holds four sets of bars (floats at
+0x34 to +0x40, read as bits): two for the party's shots and two for the enemy's. Bit 0
bars sub-kind 1 and bit 1 bars sub-kind 0, and a barred shot gets state 4 and does
nothing (fn_80143FA4 for the party, fn_8014359C for the enemy). Sub-kind 2 is never
barred, and sub-kind 3 always lands. A shot that isn't barred rolls to hit (fn_80145E0C)
and then for a second, table-driven chance (fn_80145F50). So a torpedo still hits on a round where the guns
can't reach. Spells and items with effect codes 0x6A, 0x6B or 0x74 are barred with
sub-kind 0; 0x6B is the code a cannon card carries, so these look like the damaging
ones.

**Where the bars come from** (read from the code on 2026-12-25, not watched in a run). Two sources, joined by
ship_combine_channel_flags (0x80157150). One is the script's own bars, published with the round. The other is
worked out from where the ships are: each turret marks its firing arc on its ship's board as it starts (0x8014BD90,
0x8014F834: 128 cells round the ship and a range of heights, one board for sub-kind 0 and one for sub-kind 1), and
ship_board_mark_range_lanes (0x80157360) looks up the bearing to the other ship at frames 79 and 319 of the round,
the first shooter's and the second's. A bearing outside the arc sets the bar.

**Who has the upper hand.** fn_80147CC8 decides each round: the two ships' +0x24 values
are compared, each with a random spread of up to a quarter of their sum, unless the
round's winner is fixed or the party's side flag 0x08 is set (then the party wins). The
enemy's spread is drawn first (the port drew the party's first until 2026-11-18: "The
clash's two draws" below). The
result picks which of a side's two sets of bars applies.

**Damage** (fn_80146BF4): twice the attack minus the defence, at least 0, times the
round's factor for that side, with a random spread, then scaled by one of the target's
six element values (+0x28), and by one more constant when the target's card is a Guard.

**Effects.** Spells, items and crew commands resolve through 18 handlers
(`lbl_802E5DB0`, codes 0x64 to 0x75, dispatched by fn_80146000). Among them: repair by
the hull's deficit, a 1.5 times boost for one round to attack, defence, speed and all
five weapons (undone by fn_801447A0 at the round's end), four timed stat changes per
side (fn_80144A7C counts them down), and one-round side flags: 0x02 makes the other
side's cannon fire do nothing, 0x08 wins the upper hand, 0x20 halves costs and 0x40
doubles the round's Spirit gain. Which named command sets which is not traced.

**The round's end** (fn_801447A0) adds the party's Spirit gain (+0x0C of the ship
state, twice under flag 0x40) up to the limit, and clears the side flags.

**The clock.** fn_801299B4 advances the battle clock `lbl_803472E0` by the rate
`lbl_803472DC`. When a round ends it counts it, and when the count reaches a multiple
of the rounds per turn (`lbl_803472D0`) it sets the rate to 0: the battle stops for the
menu at the end of every turn. fn_80129DD0 compares the clock for equality with whole
frame numbers, so the rate is only ever 0 or 1.

**Winning.** When the enemy's hull empties, fn_8014419C copies values from the enemy
ship's record (`lbl_802D6934`) and checks up to three bonuses through eight conditions
(`lbl_802E5D50`): always, 1, 10, 20 and 50 per cent, the party's hull at or over a
fraction of its maximum (fn_80143200), and two story flags. These look like the rewards
and the drops.

## Against Dolphin, on the AI-rules fix

Each battle Endymion played to session 37, replayed on the fix that puts the rule files in
host order (e30bf5dd): the session as played up to the battle, then the party held and
the enemy at full HP (`--invincible-from`), the ring held on Attack and A, Down × k, A
groups for the menu. Dolphin
replays the port's recorded pad through `oracle.py replay --follow` with the port's seeds
(2026-11-17). Each row is the enemy's card in rounds 1 to 4 of a turn, read from the
ship-battle table (`[0x8034727C] + 0x52 + round × 0x3E`: kind; +6 the weapon unit).

**Black Pirates' ship (route 503, session 22).** The same plays; the first turn's order
is the random roll's. Both runs drew from the one random chain from the battle's seed,
and Dolphin dealt one frame later (22 draws), so its "random at most 20%" rules read
other numbers.

| Turn | Port | Dolphin |
| --- | --- | --- |
| 1 | Black Cannon, Focus, Evasive Action, Evasive Action | the same |
| 2 | Black Torpedo, Black Cannon, Black Cannon, Black Cannon | the same set |

**Recumen (route 506, sessions 20 and 21).** Turns 1 to 3 the same, card for card, 31
frames apart: none, none, Focus, Red Ray (cannon unit 0); Focus, Red Ray, none, none;
none, Focus, Red Ray, none. The effect pairs at the same moments are near pixel for
pixel, the black frame at 15,768 included.

**The Lynx (route 507, session 21).** All four turns the same, the magic too: Increm
(skill 0), Pyri (23), Wevlen (22) and Focus in the first, then Taking Aim and the Lynx
Torpedo; Dolphin 39 frames behind. Captures:
`build/shipsweep/share/507_lynx_port_vs_dolphin.jpg` (local only).

**Route 520 (session 34).** Turn 1 differs in round 2 by the roll (guard in the port,
cannon unit 1 in Dolphin; the same chain, Dolphin's deal 7 draws later). Turn 3 is the
one below.

**Vigoro's Draco (route 530, session 37).** Every turn the same, card for card, dealt at
the same port frames (43,431, 46,871 and 50,655; Dolphin 1,168 frames behind).
r530a.tec has no random rule, so this is the whole moveset:

| Turn (rule row) | Rounds 1 to 4, port and Dolphin |
| --- | --- |
| 1 (row 0) | Draco Cannon (cannon unit 3), cannon unit 2, guard, cannon unit 1 |
| 2 (row 1) | cannon unit 2, Focus, Draco Cannon, cannon unit 1 |
| 3 (row 0) | the same as turn 1 |

The first card is the named Draco Cannon, on the Delphinus, in both (round 1 at 43,431:
11,680 damage in the port, 12,250 in Dolphin, where Enrique is a level lower because the
deck soldiers' fight before it ended early). Captures:
`build/shipsweep/share/530_draco_round1_port_vs_dolphin.jpg` (local only).

**Bluheim (route 531, session 37).** The same plays wherever r531a.tec's rule has no
roll; every difference is a "random at most n%" rule taking the other branch:

| Turn (rule row) | Port | Dolphin |
| --- | --- | --- |
| 1 (row 0) | cannon u2, Focus, none, cannon u1 | cannon u2, Focus, guard, cannon u1 |
| 2 (row 1) | cannon u2, guard, cannon u1, cannon u2 | cannon u2, cannon u1, guard, cannon u2 |
| 3 (row 2) | cannon u1, Focus, Focus, cannon u0 | cannon u1, none, Focus, cannon u0 |
| 4 (row 6) | cannon u2, cannon u1, none, Focus | cannon u2, cannon u1, guard, guard |

The rolls were traced on both sides: in the port, a log in ship_ai_evaluate_rule's kind 3;
in Dolphin, `oracle.py replay --trace-break 8014593C`, the instruction after its rand
call (r3 the roll, and rand's state). The battle's seed is matched (0x8053AA90, port
frame 50,780, Dolphin 51,958), and every roll on both sides is a call of the one chain
from it. Each turn's rolls are consecutive calls at the deal, one per random rule in
round order, and each value is the chain's at that call (rand() % 100 against the limit):

| Turn | Port: chain call, rand % 100 | Dolphin: chain call, rand % 100 | Dolphin's offset |
| --- | --- | --- | --- |
| 1 (limits 80, 75, 60) | 9,939: 39, 15, 45 (pass, pass, pass) | 9,945: 40, 76, 46 (pass, fail, pass) | +6 |
| 2 (70, 80) | 109,954: 76, 10 (fail, pass) | 109,195: 40, 81 (pass, fail) | -759 |
| 3 (70, 30) | 295,258: 11, 76 (pass, fail) | 295,000: 25, 27 (pass, pass) | -258 |
| 4 (60, 70) | 426,568: 22, 78 (pass, fail) | 425,677: 99, 41 (fail, pass) | -891 |

Turn 1's +6 is one frame of the six calls a frame the battle draws while it waits: Dolphin
dealt a frame later. From turn 2 the chains are hundreds of calls apart because turn 1's
plays differed (guard against none): about 100,000 calls are drawn between two deals, most
of them by the round's effects, and a different play draws a different number. So the
streams agree call for call and only the position of the deal differs, as the replay's
menus close a frame apart; no roll lands differently on the same call. Turn 4 shows it
too: the Dolphin run with the rand watch on (`--watch 803469A8:4`) dealt at a call that gives
none, Focus, as the port played; the two runs without it gave guard, guard.

### Turn rows past the end of the file

The battle's script chooses the turn's row of rules (`lbl_803472BC`, set by
ship_route_commit_selection), and nothing checks it against the file. Route 520's script
picks row 2, and r520a.tec has two rows (164 bytes: eight rules and the {-2, -2}).
ship_ai_evaluate_rule then reads the arena after the file. Dolphin's bytes there
(2026-11-17, `[0x80347048] + 0xA0` to `+ 0xFF`): the end marker, zeros to the 32-byte
aligned length 0xC0, the next block's header (`80E86F00 80EE0C80 00000820` and zeros)
and that block's first bytes (`80E87540 000007E0 00000000 FFFFFFFF ...`). As rules:

| Round | Rule read | Play |
| --- | --- | --- |
| 1 | the end marker as a test (kind -2: no test passes) | its fail play, zeros: cannon unit 0 |
| 2 | "party hull at most 0%" | fails into the header's first word: kind 0x80E8, none |
| 3 | "party hull at most 0x820 = 2080%" (the header's size) | passes: cannon unit 0 |
| 4 | "party hull at most 0%" | fails into the next block: cannon unit 0 |

The port read its own heap there and played none in round 3. It now gives the buffer
those 64 bytes after the padding (`skies_ship_rules_retail_tail`,
src/formats/battle_data.c) and logs the row, so the turn is retail's: cannon, none,
cannon, cannon. The bytes are what the arena held in this battle; a file that ended
elsewhere would read others, but 520 is the only route Endymion's sessions reach whose
row is past its file (503, 506, 507, 509, 514, 515, 518, 521, 522, 524, 530 and 531
stay inside theirs).

### Parts drawn at the wrong matrix

A ship is its hull and a few dozen part actors (guns, masts, propellers, the Draco's bow
cannon), each a task that takes its leader ship's matrix from the ship task's work
(retail +0x1D4) and draws its model there. On the host that work block keeps a host
pointer near its start, so everything from retail +0x2C on sits 0xC later
(`SHIP_WORK_SHIFT`, ship_work.h). Two of the five follower tasks,
ship_actor_follow_leader_task (0x8014D1F4) and ship_actor_follow_leader_swing_task
(0x8014D658), still read +0x1D4: their matrix came 12 bytes early, three floats off, so
row 0 began with the last three floats of the matrix before it. The parts were drawn
at the origin or tens of thousands of units away, out of view (since 2026-10-09).

Found on the Draco (route 530, 2026-11-17): Dolphin drew the bow cannon from the battle's
intro on, the port only in the Draco Cannon's close-up (another actor). Breakpoints on
the two model draws in Dolphin and a trace in the port listed every model drawn on the
same frame; the port's arena lines up with retail's (every model at Dolphin's address +
0x10937840), so they matched one for one, all drawn. The matrices did not: the
swing task's four parts at the Draco's (1332, -600, 3008) in Dolphin, (0, 0, -1) in the
port; four of the Delphinus's parts (model 0x810CDFB8 in Dolphin) at ±1700 and 61,193
units. The fix reads +0x1D4 + `SHIP_WORK_SHIFT`. Captures:
`build/shipsweep/share/530_draco_cannon_fixed.jpg` (port before, port fixed, Dolphin;
local only).

What the fix changes in the battles compared before it (port before, port fixed and
Dolphin at the same port frames, pixels that differ by more than 60 counted per frame):

| Battle | Parts the fix brings back | Unchanged |
|---|---|---|
| 503 Black Pirates | Little Jack's golden bow ram | the Black Pirates' ship |
| 506 Recumen | Little Jack's bow ram | Recumen |
| 507 Lynx | Little Jack's bow ram | the Lynx: its follower parts (six follow, six swing) draw the same before and after, under 110 pixels in every frame |
| 520 Gregorio | the Delphinus's lit bridge windows (the hull showed grey through before) | the Gregorio cruiser; nothing differs outside the Delphinus close-ups (port 15,523 to 15,583) |
| 530 Draco | the Draco's bow cannon, four Delphinus parts | |

Little Jack's ram is follow-task part 0x50; before the fix it was missing in every frame compared,
battle view and menus alike. With the fix each of these frames matches Dolphin's.
Captures (local only): `503_506_bow_ram_old_fixed_dolphin.jpg`, `507_parts_old_fixed_dolphin.jpg`,
`520_delphinus_bridge_old_fixed_dolphin.jpg` in `build/shipsweep/share/`.

### The rest of Endymion's battles, on the Lua scripts

The other battles from Endymion's sessions, compared on 2026-11-18 with enemy AI running
through the Lua scripts converted from the rule files (the default since that day). Each
port run with the scripts played the same cards, and drew the same random numbers every
frame, as the earlier run with the retail interpreter (509, 514, 515, 518, 521, 522 and
524), so no difference below comes from the Lua path. Dolphin replays the port's pad as
above, with the battle's seed matched, and `--trace-break 8014593C` gives every roll's call
on the chain; the table lists the call each side's rolls were at in each deal.

| Route | Enemy | Turns | Against Dolphin |
| --- | --- | --- | --- |
| 509 | De Loco's Chameleon | 4 | turns 1 to 3 the same; turn 4 round 4 differs by a roll; round order differed from the clash bug (see below) |
| 514 | Grendel | 4 | turns 1 to 3 the same; turn 4 rounds 3 and 4 differ (see below) |
| 515 | Grendel | 4 | every turn the same |
| 518 | Valuan Gunboat | 3 (4 in the port) | turns 1 and 3 differ by rolls; Dolphin's gunboat sinks after turn 3 |
| 521 | the same ship as 522 | 4 | every turn the same (its rows have no random rule) |
| 522 | Auriga | 4 | turns 1, 3 and 4 differ by rolls |
| 524 | Anguila | 5 | turns 2 and 3 differ by rolls |

The plays, port and Dolphin, where they differ:

| Route, turn | Port | Dolphin |
| --- | --- | --- |
| 509, 4 | Focus, cannon u1, cannon u2, none | Focus, cannon u1, cannon u2, Focus |
| 514, 4 | Focus, cannon u2, guard, cannon u1 | Focus, cannon u2, cannon u2, cannon u0 |
| 518, 1 | cannon u0, none, cannon u0, guard | cannon u0, cannon u1, cannon u0, cannon u1 |
| 518, 3 | cannon u2, guard, cannon u0, cannon u0 | Focus, guard, cannon u0, cannon u0 |
| 522, 1 | cannon u2, cannon u0, cannon u1, Focus | cannon u2, guard, guard, Focus |
| 522, 3 | cannon u0, Focus, Focus, cannon u3 | none, Focus, Focus, cannon u3 |
| 522, 4 | cannon u1, cannon u2, cannon u0, cannon u0 | cannon u1, cannon u0, guard, cannon u0 |
| 524, 2 | Focus, cannon u0, Focus, cannon u0 | Focus, guard, Focus, cannon u0 |
| 524, 3 | cannon u0, Focus, guard, none | cannon u0, Focus, cannon u0, none |

Every differing round is a "random at most n%" rule. The rolls, as calls of the chain from
the battle's seed (518: 0x5B01E5D2 at port frame 31,252; 522: 0x7F1E96E3 at 22,769; 524:
0xAE50B192 at 29,645), each value the chain's at its call on both sides:

| Route | Turn 1 | Turn 2 | Turn 3 | Turn 4 |
| --- | --- | --- | --- | --- |
| 518 | 19,803: 85, 75 / 19,821: 65, 42 (+18) | 39,552 / 41,565 (+2,013) | 64,666 / 66,506 (+1,840) | |
| 522 | 23,529: 94, 99, 87, 28 / 23,547: 59, 9, 45, 53 (+18) | 44,664 / 47,765 (+3,101) | 72,709 / 75,159 (+2,450) | 100,359 / 100,220 (-139) |
| 524 | 7,257: 40 / 7,263: 10 (+6) | 33,053: 10 / 34,441: 96 (+1,388) | 59,463: 81 / 60,402: 20 (+939) | no roll |

As on 531, turn 1 is a few frames of the six calls a frame the battle draws while it waits
(Dolphin's replay closed the menu one or three frames later), and from there the plays and
effects that differ draw different numbers of calls. On 518, Dolphin's gunboat took more
damage over the first three turns and sank at the end of turn 3 (port frame 40,138, the
results screen), while the port's fought a fourth turn: the party is held at full HP, the
enemy is not, and with other rolls the damage differs. Captures (local only):
`518_gunboat_sinks_after_turn3_in_dolphin.jpg`. On 522 even round 1's order differs, the
party's Prototype Cannon first in Dolphin and the Auriga's Blast Charge first in the port,
from the same rolls (`522_round1_order_port_vs_dolphin.jpg`). Where the plays are the
same, the effects match frame for frame apart from the random particles (the rays of the
Anguila's Bite: `524_anguila_port_vs_dolphin_turn1.jpg`).

### The clash's two draws

On 509 the turns played the same cards in both, and turn 1's four rolls were the same calls
of the chain (15,491 to 15,494, values 66, 84, 73, 45), yet turn 4's rolls were 434 calls
apart. A Dolphin run with every frame's rand state (`--watch 803469A8:4`) and captures at
the same port frames showed round 1 playing in another order: Little Jack's Main Cannon
first in the port (its effect draws 65, 124, 56 and 78 calls), the Chameleon's Type D
Torpedo first in Dolphin, then the Main Cannon with the same 65, 124, 56, 78. Each action
drew the same calls on both sides; only who went first differed. Captures (local only):
`build/shipsweep/share/509_round1_order_port_vs_dolphin.jpg`.

That order is the clash (ship_card_score_clash, 0x80147CC8; called by fn_80144CE4 for each
round's card at the deal, the eight calls after the rolls): each side's +0x24 strength
plus `rand() % range`, compared. The decomp writes both draws in one expression, and C
leaves their order open. Retail's code (auto_01_80147CC8_text.s) adds its first draw
(0x80147D4C) to the enemy's strength and the second to the party's; the port's arm64 code
added the first to the party's. So every contested clash in every ship battle gave each
side the other's number. With the draws taken in retail's order, the port's turn-4 rolls
on 509 sit at calls 98,757 and 98,758 against Dolphin's 98,773 and 98,774: 16 calls, one
frame of the menu's waiting draws, as the replay closed the menu a frame later. The
battles compared before the fix (503 to 531 above) carried the same swap from their first
clash on, so part of their later offsets came from it too.

The battles rerun on the fix (2026-11-18), against the same Dolphin runs:

| Route | On the fix |
| --- | --- |
| 509 | turns 1 to 3 the same; turn 4's rolls 16 calls after the port's (434 before) |
| 514 | turns 1 and 2 the same; this Dolphin run dealt turn 1 a frame later (+16 calls), and the clashes went apart from there |
| 515, 521 | every turn the same, as before |
| 518 | unchanged: its clashes go the same way in either order, and turn 1 is +18 |
| 524 | turns 1 and 2 the same (turn 2 differed before); turn 1 is +6, so later rolls fall elsewhere |
| 522 | not comparable: session 34's replay meets 520 first, which now plays out differently, so 521 starts 380 frames later and 522 2,524 later, off the recorded pad |

The turn-1 offsets are the replay's, not the game's: two Dolphin runs of the same replay
dealt 509's first turn at offset 0 and at +16, and 514's played turns 1 to 3 as the
port's in one run and dealt turn 1 at +16 in the next. The menu closes on an
A press that Dolphin's sync lands a frame either way, and each frame the menu waits draws
16 calls on 509 and 514 (6 on 524 and 531). A replay recorded before a fix that changes how
long a battle lasts drifts from that battle on, as session 34 does from 520.

`tools/port/randorder.py check` (in tools/checks.sh) fails on any statement that draws
from the random chain twice; this was the only one in the game and engine sources.

## The camera and the lanes

The battle's camera is scripted: fn_8012910C samples a Ninja camera motion (an NCAM
chunk in the battle's model file, 500 frames) for the eye and target, and submits it
as camera request kind 1 (fn_8022DAE8). At the command menu it holds a wide view with
Little Jack small in front of the island and the Blackbeard off screen.

Each ship flies a lane in a baked table (`lbl_80346FD4`, two tracks of four lanes of
0x18-byte samples: position and three angles). fn_8015635C builds a lane per entry of
the selected route (`lbl_803472A8`: 0x58-byte entries, duration at +0x04, start frame
at +0x08) with fn_80157948, which samples the ship's route motion once per frame of the
duration and pads 120 extrapolated samples before and after. The ship task reads its
place from the table each frame (fn_80157684 through fn_801575C8). At the first menu
Little Jack sits at (150, 25, 0).

The first battle has three phases, each a new ship-battle set-up on route 500 with
Baltor's lines between them. It ends with "Blast! You w..." from Baltor and returns to
the world map.

## Cheats

`--easy-battles` keeps the party's hull and spirit full and the enemy's hull at 1 in a
ship battle (docs/cheats.md).

Driving one from a replay (the ring, the weapon list, the frames of the first battle):
the development notes.
