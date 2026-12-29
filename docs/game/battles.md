# Battles

How a party battle runs underneath: the round, the command ring, who goes first, the
hidden board everyone stands on, what a sword swing is made of, where Spirit comes
from and how enemies decide what to do. Ship battles have
[their own page](ship-battles.md); how a battle starts is in
[random-encounters.md](random-encounters.md).

Most of this is **read from code** (the port's `src/game/battle` and the decomp's
decompiled source), in November 2026, while designing
live battles. Where something has been seen running,
the section says so; [who is inside an area](#who-is-inside-an-area) was traced in
runs of the port. Functions are called
by address here, as in the decomp; `python3 tools/port/names.py find fn_80086308`
gives a function's name in the code (`battle_command_weapon_attack`) and where it is.

The game's own word for a combatant is a **slot**. There are twelve: 0 to 3 are the
party, 4 to 11 the enemies.

## A round, phase by phase

The battle mode's state machine (`fn_8000A118`) runs one of ten phase handlers each
frame (`lbl_802DAE50`, indexed by `lbl_8034733C`; the order is the decomp's, read from
the retail ELF).

| Phase | What happens | Function |
| --- | --- | --- |
| 0 | The sequence is set up: twelve command records and the first mode | `fn_80071990` |
| 1 | The party chooses. The command ring opens for each member in turn; B goes back to the previous member | `fn_800715F0`, `fn_8007181C`, the ring task `fn_8007CAB0` |
| 2 | The turn order is built, and the enemies choose | `fn_80070C18` |
| 3 | The next slot in the order starts its action | `fn_800708C0` |
| 4 | The game waits for that action to finish | `fn_80070848` |
| 5 | The fallen are removed. If a side is gone the battle ends; otherwise the next slot acts (back to 3), or the round is over (6) | `fn_8007050C` |
| 6 | Upkeep: regeneration, costs, statuses and countdowns age, resistances return to normal, Spirit recovers. Then the next round | `fn_8006FD6C` |
| 7 | Victory: the results screens and rewards | `fn_8006F4B0` |
| 8 | The party lost | `fn_8006F424` |
| 9 | A side ran | `fn_8006F020` |

You know the shape of this from playing: everybody picks, then everything plays out.
What the code adds is that **the enemies pick after you do**. Their scripts run in
phase 2, once the party's four commands are locked in and before anything has
happened.

## The seven commands

A slot's command is a small number in its command record (`lbl_80309174`, one 0x20-byte
record per slot, the kind at +0x00, the spell, S-move or item at +0x06 and the target
at +0x04). For the party the number is the command's place on the ring, counted from
the right-hand end:

| Kind | Command | What its handler does | Function |
| --- | --- | --- | --- |
| 0 | Focus | Plays the focus motion and adds the member's Spirit value to the gauge | `fn_80085ADC` |
| 1 | Magic | Runs the spell's effect and applies it to its targets | `fn_80085064` |
| 2 | S-Move | The same handler as Magic, with the S-move's record | `fn_80085064` |
| 3 | Attack | Walks to the target and swings (below) | `fn_80086308` |
| 4 | Guard | Sets the guard bit and ends the turn | `fn_80085C88` |
| 5 | Items | Uses the item; some items have a chance to be used up | `fn_80084A08` |
| 6 | Run | Rolls the escape | `fn_800858B8` |
| 8 | Vyse's special commands | Blue Rogues and Prophecy, which take Run's place on the ring when they are available | `fn_80084C78`, `fn_80084E38` |
| 11 | Can't act | The slot's turn is skipped | |
| 12 | An enemy's action | Enemy moves come from their own table (`lbl_802AD440`) | |

Kinds 7, 9 and 10 exist in the switches and haven't been identified. The party's
handlers are chosen by `fn_80086C68`; that Magic is 1 and S-Move 2 is read from the
S-move checks in `fn_80082134` and from the ring's order in the spell tests (Attack is
where the ring opens, S-Move one step right, Magic two).

Two small things the handlers show:

- **A failed Run is a Guard.** When the escape roll fails, every able party member
  gets the guard bit for the rest of the round (`fn_800858B8`). The game is kinder
  than it looks.
- **Guard works from the top of the round.** The order builder sets the guard bit
  when it sees the command, before anyone has acted, and a guarding member isn't put
  in the turn order at all.

## Who goes first

`fn_80070C18` gives every slot with a command a key and sorts them.

- Commands that should happen before anything else get a fixed key, by character.
  `fn_8006EE54` decides which those are: Run, S-moves whose record marks them (the
  shields, by the look of it), a few enemy moves and Prophecy.
- Everything else gets its **Quick** (member +0x88) plus a random amount below half
  the average Quick of everyone acting.

So Quick decides order and nothing else: everyone acts once a round however quick
they are. And the spread is wide. With half the average added at random, a slightly
slower character beats a slightly quicker one often.

In a first strike or an ambush only one side is in the order for the first round
([random-encounters.md](random-encounters.md)).

## The board nobody sees

You know that characters wander about between turns and that who gets caught by an
area attack feels like luck. Underneath, a battle is played on a board.

- The battlefield is a **9 by 9 grid of cells** inside a ring of wall cells
  (`fn_800840BC`). Each stage supplies its own cell map, so a stage can block cells.
- Every slot is a **piece** (`battle_piece.h`): a cell, the cell it came from, a path,
  and a footprint. Big enemies cover several cells.
- At the start each piece takes its cell from the formation, or a random free one:
  the party in rows 6 and up, the enemies in rows 1 to 5 (`fn_80084570`).
- A piece finds its way to another by a search across free cells (`fn_80082D8C`), and
  "can I reach it" is whether the other piece is in the ring of cells around its own
  footprint (`fn_80083558`).
- Distance is counted the way a board game counts it: the longer of the two
  directions plus half the shorter (`fn_80083878`).

The decomp's notes call these pieces "ships", from a first guess at what the board was
for. They are the twelve battle slots.

The board is where the rules think everyone is. There is a second, plainer grid for
where the models really are: the battlefield is 135 units square, in the same 9 by 9
cells of 15 units, and every frame each character writes its id into the cell under
its feet (`battle_character_mark_grid_cells`; a large enemy into the eight cells around
it too). That second grid is what the moves with an area read, below. At rest the two
agree: in every snapshot of the traced runs, every character stood exactly on a cell's
centre.

## What a sword swing is made of

The Attack command is a state machine on the attacker's piece (`fn_80086308`). It is
worth seeing in full, because it is the whole of a "turn" for the most common action
in the game.

1. Plan a path to the target. If there is none, skip to step 4 and attack from where
   you stand.
2. Wait until the piece has settled (motion 22), then stand ready (motion 0).
3. Walk the path one cell at a time (motion 4).
4. When the attacker touches the target, dispatch the target's reaction and start the
   swing: motion 5, or motion 6 when the hit that was rolled is a critical. The
   target's piece goes into its "being hit" state at the same moment.
5. The damage lands when the swinging character's motion reaches its hit
   ([below](#when-the-damage-lands)). If the hit also carried a status, the piece
   applies it once the swing is up.
6. If the target counterattacks, take it (motion 18).
7. Wait for both pieces to settle. An attacker that died in the exchange falls
   (motion 14) and is retired; otherwise it goes back to idle and reports its turn
   done.

Every piece has the same numbered motions, which is how one state machine serves six
characters with different weapons: 0 is idle, 4 walking, 5 and 6 the two swings, 9
Focus, 10 running away, 14 falling.

A weapon attack is this and nothing more. Spells, S-moves, items and enemy specials
are different: each is played by an **effect script**, a list of named commands that a
command task plays, `MOT PLAY(FP)`, `CAMERA EFFECT`, `SE REQUEST`, `MAGIC HAICHI` and
dozens more, stored in the `.std` files. That is why an S-move can be a little film and
a sword swing can't.

## How a spell is staged

Every spell, S-move and enemy special is a little film in the `.std` files, and the
film is a list ([effect-scripts.md](../effect-scripts.md) has the format; counts from
the disc, 2026-11-18). A character's command file holds **scenes**, one per action, and
when the character enters an action every command of its scene starts at once, each
with its own start and end frame: a sound at frame 0, the camera at 0, a model at 12
gone by 30, a ring of sparks at 18, the hit ring at 30. There is no sequencing beyond
the frame numbers. The disc holds 1,828 scenes and 22,443 commands of 101 kinds.

The work is split between files in a way that explains a lot about the game. Every
party member's record table sends all 36 spells to the same casting motion, and their
own command file holds only their S-moves; what a spell looks like is a scene in
`common.std`, shared by everyone, and what it looks like to be hit by it is another
scene in `damage.std`, keyed by the same move number. That is why any character's Sacri
looks the same. S-moves are the long ones: one party S-move is 227 commands, and the
longest scene on the disc is 449.

Only 162 of the 625 move scenes contain one of the commands that decide who is hit
(below). The rest hit their one target by a route that is still to find.

## Hits and damage

One chain resolves a weapon hit (`fn_80081B94`, `fn_80010B64`, `fn_80010A40`,
`fn_800108EC`).

- **Hit, miss or critical.** A roll from 0 to 100 against
  (100 - the attacker's hit + the target's dodge) / 2. Only a target that is able to
  dodge can be missed. A second roll against the attacker's critical value can make
  the hit a critical.
- **Power** is attack times 2, minus defence.
- **Spread:** 97.5% to 102.5% of power, at random, plus 1 point one time in eight.
- **Element:** scaled by the target's value for the attack's element, in tenths. The
  target has six values, one per moonstone colour.
- **Guard:** halved when the target's guard bit is set.
- **Cap:** 9,999.

After a hit the target picks a reaction (`fn_8002EB4C`). A counterattack is one of
them; this one has been seen in runs, in the port and in Dolphin
(the lesson).

**Raising is a roll too.** Risan, and its crystal, go through the same check as a status
(`fn_800696A8`, `fn_80010F9C`): a roll from 0 to 99 (90 and more count as 100, under 10 as 0)
times the fallen member's own resistance to falling, over 10, has to beat the spell's 50. The
caster's strength cancels out. At the plain resistance of 10 that is 49 times in 100, and
whatever lowers it, which is what protects a member from instant death, makes them harder to
raise (read from code, 2026-12-26). In four boss fights the bot's Risan worked 11 times in 39,
Riselem, which doesn't roll, 15 times in 15.

## When the damage lands

Rolling a hit and taking the HP are two separate moments, with the swing between them.
This is read from the code (2026-11-16); it has not been traced in a run.

1. **The roll fills in a result and changes nothing.** When the attacker touches its
   target, the rules resolve the blow (`fn_80082134`, which for an Attack calls the hit
   chain above) and leave the answer in the target's piece: the amount, up to three
   status results, and a byte that says a result is waiting. The target's motion record
   gets the kind of blow: 0 a miss, 1 a hit, 2 a critical, 3 guarded, 4 "takes nothing",
   5 knocked out. HP is untouched.
2. **The swing's hit event lands it.** A character's motion carries its own hit event.
   When the attacker's swing reaches it (`fn_8002E5D0`), the event goes to the target
   (`fn_8002ECA4`), which takes the waiting result out of the piece (`fn_80081EF4`) and
   applies it as one effect (`fn_8002DD8C`, `fn_8002BD88`). For a weapon blow the effect
   is kind 0, plain damage (`fn_8002DC14`): HP drops by the amount. The same event hands
   the target's character the amount to show and tells it how to react: dodge, flinch,
   guard, or fall.
3. **A status comes separately.** If the weapon's status roll succeeded, the attacker's
   piece applies it once the swing is up, as a second effect of a kind that sets the
   status without taking the damage again. Two of the status kinds are instant
   knock-outs.
4. **A knock-out is bookkeeping first, then a fall.** The moment HP reaches 0
   (`fn_8002BC4C`) the member is marked down and stripped of statuses and stat changes.
   A fallen enemy is counted, its two rewards are added to the battle's totals, its drop
   is rolled, and the party member who was acting gets the kill on their record. The
   fall itself comes after: the target's piece plays motion 14, and when that ends the
   piece gives its cells back to the board and is removed (`fn_8008CDA8`). The upkeep at
   the end of a round does the same for anyone who could not pay a per-round cost
   (`fn_8006FD6C`), which is the one place the game knocks someone out with no action
   playing.

**Counters build up.** The chance of a counterattack is not a fixed number. Every member
keeps a running chance. Each time they take damage it rises by their counter value
(`fn_80010538`), and each hit on them rolls against it (`fn_800819D0`). When the counter
happens the running chance goes back to zero. So the longer someone has gone without
countering, and the more they have been hit, the likelier the next counter is. A
knock-out blow, a critical and an instant knock-out status are never countered. The
counter itself always hits.

**Filters that only exist during an action.** While an action is playing, an effect is
checked against the target first: a target flagged immune takes status kinds as plain
damage or not at all, and two per-round flags make a target take nothing at all or
nothing from magic. An effect applied at any other moment skips those checks. The
upkeep's cost is the only classic case.

## Spirit

The battle's Spirit is one record for the whole party (`lbl_80347390`: the limit at
+0x06, the current value at +0x08, the value the gauge shows at +0x0A; the addresses
were confirmed with cheat watches in the spell tests).

- **Each round** the upkeep adds, for every party member able to act, that
  character's per-round value plus the member's bonus, up to the limit
  (`fn_8006EF48`).
- **Focus** adds the 16-bit value at +0x1C of the member's party record
  (`fn_80085ADC`).
- A member under certain statuses (flags 0x3100) gives nothing either way.
- The S-move menu greys out what the gauge can't pay for (`fn_8007BC6C`).

And the enemies can see it. Three of the tests an enemy script can make
(`fn_8008B470`, `fn_8008B4A0`, `fn_8008B4D0`) read this record: is the party's Spirit
at or below a quarter of its limit, at or below half, or full? Sitting on a full gauge
is something an enemy can be written to answer.

## Moonstone colours and magic experience

A party member's weapon colour is one byte in its battle record (member +0x100): 0
green, 1 red, 2 purple, 3 blue, 4 yellow, 5 silver. The battle takes it from the party
record (+0x0F) at the start and writes it back at the end, and the menu's element icon
is tinted from it (`fn_80025518`). The damage code uses it as the element of that
member's weapon attacks.

At victory the results code (`fn_8006F4B0`) does something generous. For **each**
party member still standing, it takes the colour that member's weapon has at that
moment and gives **every** standing member magic experience in that colour: the
battle's level value, and twice that to the weapon's owner. So four members holding
four colours train everyone in four elements, and what counts is the colour held when
the battle ends, not the colours used during it.

Where the colour is changed in the middle of a battle hasn't been found yet.

## Who a move can target

Every spell, S-move, item and enemy move has a targeting code (`fn_80078478` looks it
up), and the menu code turns it into what you see after choosing the move
(`fn_8007B958`):

| Code | You pick | The move reaches |
| --- | --- | --- |
| 0 | nothing | the user |
| 1 | a party member | that member |
| 2 | nothing | the whole party |
| 3 | an enemy | that enemy |
| 4 | nothing | every enemy |
| 6 | nothing | everyone |
| 0x20 to 0x3F | an enemy | an area on the enemy side, around the one you picked |
| 0x40 to 0x5F | nothing | an area on the enemy side that you don't aim |
| 0x60 to 0xC7 | a party member | an area on the party's side |

The last three rows are the positional moves, the ones where it matters where
everybody happens to be standing. A confused member's enemy-area move is turned into
a party-area one.

## Who is inside an area

This is the part every player has felt and nobody could see. It was traced in the
port on 2026-11-16 (`--trace-area`, [flags.md](../flags.md)): the deck battle of
session 35 with every spell and S-move of Vyse, Aika, Fina and Enrique, and a random
battle against four enemies. Not yet compared with Dolphin.

**The rules don't decide; the move's effect does.** When a move with an area goes off,
the rules give every slot on the target side a result: the damage is worked out for
all of them (`fn_8007EBBC`, `battle_action_damage`). Then the move's effect script
plays, and one of its commands picks who the effect really reaches, by where they
stand. Whoever it reaches goes into a hit motion and takes the result. Everyone else
is let off, and their result is thrown away (`fn_8007FD20`). In the trace, the slots
that lost HP were exactly the ones the effect picked, every time, and the rest of the
side were exactly the ones let off.

The effect picks in one of three ways that are known, and all of them work in cells.

**A square of cells around the target** (`RANGEHIT`; `fn_8001D628`). The square is 3,
5 or 7 cells on a side, lined up with the stage and centred on the cell of the target
you picked. Anyone on the target's side standing in it is hit. Wevli is 3 by 3, Wevles
and Wevlum 5 by 5 and Wevlen 7 by 7, which on a 9 by 9 field is very nearly everyone.
Enemies have them too: the deck boss's blast (targeting code 0x61, an area on the
party's side) took 3 by 3 around its target seven times, catching one party member
three times and two members four times, and only ever the ones standing in the
square. In one of those, Enrique stood one cell outside it and was let off.

**Lanes from the caster through the target** (`COLISION BOX`;
`battle_target_sweep_task`). A probe leaves the caster, travels in a straight line
towards the picked target and keeps going to the edge of the field. It is one, three
or five lanes wide, the lanes 15 units apart, and whoever's cell a lane passes over is
found. The other side takes the hit; allies in the way are found and ignored. Electri
is one lane, Electres and Electrum three, Electrulen five.

And **Alpha Storm is three lanes, not a cone.** In the trace Aika stood at cell (3, 7)
and picked an enemy at (3, 3). The lanes ran down columns 2, 3 and 4: the probe passed
over Enrique at (2, 5) and ignored him, hit the target, and hit a second enemy behind
it at (2, 1). The two other enemies, at (5, 0) and (1, 4), were out of the lanes and
let off. So the way to catch three enemies with Alpha Storm is to have them in a line
behind the one you pick, as seen from Aika, or shoulder to shoulder with it. Since you
can't move Aika, you choose the line by choosing the target.

A blow at one target is the same thing one lane wide: an enemy's plain attack and
Vyse's Counterstrike counter both showed up in the trace as a one-lane probe finding
its target.

**A sweeping cone** (`CONE COLISION`; `battle_command_sweeping_hit_area_task`,
`fn_80018178`). A triangle opens out from the caster and catches every character with
a cell whose centre is inside it. This is read from code only: nothing the party cast
in either battle used it, so it is probably for enemies' breath attacks.

Moves that reach everyone on a side don't test position at all. Their effect uses an
expanding ring (`ALLHIT`, `battle_expanding_ring_task`) that reaches each character as
it grows, which only decides when each one flinches. (Read from code.)

One move in the trace fits none of these: Enrique's **Royal Blade** has an area code
and hit a single enemy each time, with no square, lane or cone. How it picks is still
to find.

## How enemies decide

Each enemy kind's config record carries a small script of six-byte records
(`fn_8008A424`). A record is a **condition** (run test number N, then branch) or an
**assignment** (use this command, with target picker number M). The tests are short
functions, and reading down the list of them is like reading the designers' notes:

- a random chance, in ten steps from 11% to 91%;
- the round is the 3rd, the 4th or the 8th, or at least the 5th;
- some enemy is at or below half, or a quarter, of its HP;
- this enemy is the last one left, or at most three remain;
- a party member has a particular status, or all of them do;
- the party's Spirit is low, or full (above).

A step is `{kind, index, next}`: a condition jumps to step `next` when its test passes and
falls to the following step when it fails, and an assignment's `index` is the command:
550 a weapon attack, 551 guard, 552 run, 500 and up a spell, anything lower an enemy
special (move `index + 36` of the enemy move table `lbl_802AD440`, whose first 36 entries
are the spells). The tests (`lbl_802DFB10`, 70 of them) and the target pickers
(`lbl_802DFC28`, 25) are listed in the enemy scripts design,
which proposes converting these programs to Lua.

The target pickers are numbered the same way. One of them picks Aika if she can be
picked, and anyone else if not (`fn_80088E4C`). Somebody on the team had it in for
Aika.

## The cameras and the music

The battle has a pad-controlled orbit camera already (`fn_800125A8`): it keeps the eye
on a circle around its target and turns and raises it from the C stick and the
triggers. The overview camera (`fn_80014474`) frames everyone from their extents and
picks its angle at random, from the same random numbers the battle uses for damage,
which is why a camera difference can change a fight.

A character the camera comes close to thins out and vanishes instead of filling the view.
Each character's state holds a fade (+0x164): 0 draws it in full, -1 not at all, and the
draw (`fn_80018B80`) takes it every frame. The camera actions call `fn_80011208` with the
one or two characters the shot is about, and it sets everyone else's fade from the
distance to the camera's eye: nothing beyond the character's radius (11.25 units, 22.5 for
the large ones) plus 7.5 units, then down to -1 three times as fast as the distance
closes. `fn_80011400` and `fn_80011394` put one character or all of them back to 0. Read
from the code (2026-12-10); not yet watched in a run.

In boss fights a music task watches everyone's HP and moves the music between even,
danger and winning ([audio.md](audio.md)).

## Not yet known

| Question | Where to look |
| --- | --- |
| How Royal Blade picks its target, and whether other S-moves do the same | The effect commands its script uses; a trace with the command names logged |
| Which moves use the cone | A trace against enemies with breath attacks |
| What sets a move's square size or lane count (the targeting code's low bits fit the squares: 0x20, 0x21, 0x22 are 3, 5, 7; but 0x25 is three lanes for Electres and none for Royal Blade) | The moves' effect scripts in the `.std` files |
| Where the weapon colour is changed mid-battle | The ring task and the party HUD |
| What kinds 7, 9 and 10 are | The command switches, with a trace |
| What the two per-round member flags are that make a target take nothing (0x10) or nothing from magic (8) | Who sets them: the command handlers and the S-move effects |
| Where in the swing the hit event sits, and whether it fires for a motion played outside an action | A run with `fn_8002ECA4` logged |
| What each numbered motion is, beyond the ones above | A run with the motion requests logged (`fn_80081168`) |
| Which event battles have scripted turns | `epevent.evp`, by playing |
