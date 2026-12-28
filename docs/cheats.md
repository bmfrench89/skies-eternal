# Memory writes for scripted runs (`--cheat`)

`--cheat <file>` makes the port write memory at given frames. A scripted run can then
set what a Dolphin run sets with the automation service's `write_memory` or with an
Action Replay code, such as the party's gold, a stat, or an enemy's HP when a battle
starts, and the two runs stay comparable. The code is in `src/features/cheats/cheats.c`. The
address mapping is `skies_retail_write_target` and `skies_retail_pointer_slot` in
`src/formats/retail_data.c`.

## Easy battles

`--easy-battles` keeps the party at full HP and every enemy at 1 HP while a battle runs
(`src/features/cheats/easy_battles.c`), for playthroughs that check scenes rather than fights:
a boss falls to the first hit. It writes the battle members (`lbl_80309DE4[0..11]`,
HP at +0x14, maximum at +0x18) every frame from the battle's set-up (fn_80077428)
until the main mode leaves battle, so the last battle's stale pointers are never
written. A run with it can't be compared with a Dolphin run that lacks the same writes.

Refilling HP between frames can't stop one hit bigger than a member's whole HP bar: the
game decides the knock-out when it rolls the hit and makes it when the hit lands, inside
one frame. Fina, whose bar is the party's shortest, fell to such a hit (2026-11-17). So
the cheat also reaches into the battle code at the knock-out itself
(`skies_easy_battles_holds` and `skies_easy_battles_spare`): no roll against a party
member predicts a knock-out (`battle_action_damage`, `battle_action_begin_on_target`), a
party member whose HP reaches 0 is put back at full HP instead of being knocked out
(`battle_member_retire_defeated`, which the two instant knock-out statuses also run), and
the hit plays without the fall (`battle_actor_apply_action_event`). The same holds for
`--invincible` and `--sparring-from`.

Dolphin can't do that: `oracle.py replay --invincible-from` only writes HP back from
outside, so a hit bigger than a member's HP knocks the member out there and not in the
port, and the two battles part from that round (session 44's Vigoro: Cannon Fire in round
2, 2026-11-20). For a fight compared with Dolphin, hold the party with `--sturdy-from`
(9999 HP, maximum too, the enemies left alone) in both, so no hit ever reaches a knock-out.
An instant knock-out (Eternum, magic 19, effect kinds 5 and 6) zeroes HP whatever it was,
so `oracle.py replay --sturdy-from` also stops at `battle_member_retire_defeated`'s entry
(a breakpoint; it needs `--seeds`) and puts a party member found at 0 HP back at 9999
before the function looks, as the port's hold does. Patching the function's code in
Dolphin instead closed Dolphin at the first battle action.

Ship battles get the same treatment: the party's hull stays full and the enemy ship's is
held at 1, so it sinks at the first hit that lands (or at the turn its script lets it
sink). The crew's spirit is kept full as well, so every cannon is always affordable
(the party record `lbl_803063F0`, s16 spirit at +0x08, maximum at +0x06). The HP a ship battle shows, and the one that sinks a ship, is each ship's
crew entry value (`lbl_80308EF8`, `src/game/include/crew_entry.h`): fn_80159F28 subtracts each
hit from it and, at 0, clears the hull and sinks the ship. The party's entry (the ship
id in `lbl_803472B0`) is held at its maximum and the enemy's (`lbl_803472AC`) at 1. The
hulls, the two side records the ship-battle table `lbl_8034727C` points at (+0x20 the
party's, +0x24 the enemy's; current at +0x18, maximum at +0x14, as fn_8014419C moves
them), are held the same way. They are written every frame from the table's set-up
(fn_801453D0) while the route id at `lbl_80311AC0 + 4` is a ship-battle route (500 and
up). `--invincible` keeps the party's HP and spirit full and leaves the enemy alone.
`oracle.py replay --easy-ships` makes the same ship-battle writes in Dolphin, every
`--or-every` frames rather than every frame, so a session played with `--easy-battles`
gets through its ship battles there too. It tells the party's crew entry by its maximum
(the party hull's), since the entry's ship id sits in a host-only task.

## The cheats menu

L + R + Start on controller 1 opens the cheats menu over the game
(`src/features/cheats/cheat_menu.cpp`): the D-pad or the stick picks a line, A changes it, and
B (or the combo again) closes it. On a keyboard with the default layout that is Q + W +
Return, T/G for up and down, X to change and Z to close. While it is open the game sees
the controller released, and after it closes the game gets the controller back once
every button is let go.

It has two toggles, random battles on foot and random battles on the world map (route
99), and two more lines, Options and Quit game (below). Once either has been turned off, the menu owns the encounter scheduler's off bit
(bit 2 of `lbl_80310B3C + 0x80`, the bit `tools/routes/no-encounters.cheat` sets) and
writes it every frame for the current route; until then it leaves the bit alone.
`--no-encounters` starts with both lines off, and `tools/run/play.sh` passes it in place
of the old cheat file, so random battles can be turned back on where the story needs
items that enemies drop.

X turns to a second page, the rates (below): random battles on foot and on the world
map, EXP, gold and magic EXP. Up and Down pick a line, Left and Right (or the stick) step
its rate through the presets, and A steps it up, wrapping round from 4x to the lowest.
X turns back. The first page keeps its two lines and its Up/Down wrap-round as they
were, so a session recorded before the second page existed replays the same; nothing
on the first page read X, Left or Right before.

Y turns to the Tools page from either page, and Y (or X) turns back. It has photo mode
(the same as L + R + Y, docs/photo-mode.md), a screenshot (the same as F12), and the field
of view (`--field-of-view`, docs/camera-control.md), which Left and Right step by 5% from
70% to 150%. Photo mode and the screenshot close the menu; while a `--replay-pad` file
plays they do nothing, since an unattended replay would hold in photo mode with nobody to
close it. Nothing in the menu read Y before, so a session recorded earlier replays the same.

With `--quick-controls` the page has one more line at its end, Quicker controls, which turns them off and on
([fps.md](fps.md#--quick-controls-the-stick-between-ticks)).

The Tools page's two lines before it, Items and gold and Party, open the pages below ("Items and
party"); B or Y goes back to the Tools page from them. They come after the page's old three
lines, so a session recorded earlier replays the same unless it pressed Up on the first line,
which wrapped round to the field of view and now lands on Party.

### Options

In a game the launcher started, the first page has an Options line above Quit game. It opens the
launcher's own options over the stopped game ([launcher.md](launcher.md#in-the-game)). A recording made
with the line says `# cheats-menu options`, as below for Quit game, and a replay that chooses it only
closes the menu: the recording holds what was changed there.

### Quit game

The first page's last line quits the game, for a player with a controller and a full screen,
who has no close button to press (a Steam Deck, itsendymion/skies-eternal#2). It asks first:
anything since the last save will be lost, with Keep playing chosen, so A twice doesn't quit;
B goes back. Quitting ends the session as closing the window does (`skies_exit(0)`, from
`skies_vi_poll_events`, between two frames). If the game is writing a save
(`card_write_in_progress`, the word the console's own reset waits for), the quit waits for it,
300 frames at most.

The line moves where Up and Down wrap on the page. A recording made with it says so in a
comment line, `# cheats-menu quit`, before its first change; a replay of an older recording
leaves the line out for the whole session, so its presses land where they did.
`oracle.py replay` reads the same line.

The menu reads controller 1 after `--replay-pad`, so a recording replays its menu use.
A replay must start the menu the same way: `play.sh` writes the session's flags to
`argsN.txt` beside `padN.txt`, to pass with the replay.

## Items and party

Players asked for a cheats menu that gives items and edits the inventory and the party
(Endymion relayed it, 2026-12-18). The Tools page opens two pages for it
(`src/features/cheats/cheat_editor.cpp`, with the game-side changes in `game_edit.c`). The
first time either opens in a run, it shows a warning instead: the game was never made to
have these changed under it, so a key item or party member the story doesn't expect can
stop a scene or lock the player out of the rest of the game, and a save made afterwards
keeps the damage. A goes on to the page, B back.

**Items and gold.** Four lines: the kind (weapons, armor, accessories, items, key items,
ship cannons, ship accessories, ship items), the item (every record of the kind with a
name, in id order, skipping the records `config/game_tables.json` finds unused), how many
the party holds, and the gold. Left and Right change a line, repeating while held. A on the
item gives one more, A on Held fills it to 99, and A on Gold adds 10,000 (Left and Right
step it by 1,000, up to the game's 99,999,999). Counts go through the shop's own
`inventory_add_count` and `inventory_remove_count`: a new item takes the first free cell of
its kind's list (the page says so when the list is full), a count stops at 99, and a cell is
freed at 0. A count is never taken below what is in use, the weapon, armor or accessory a
party member wears (the inventory counts those, `inventory_spare_count`) or a cannon or
accessory fitted to the ship (`game_progress` +0x1580 and +0x158A), so nobody is left
wearing something the party doesn't own.

**Party.** The six characters, each with their level and whether they are in the party, and
a line that heals the party. A puts a character in or takes them out through
`party_member_join` and `party_member_leave`, the script commands the story uses: joining
sets the character's "in the party" and "has been in the party" flags (0x408 and 0x402 +
member), adds what they wear to the inventory, sorts and recounts the party, and a first join
gives the character their starting level and equipment; leaving keeps their weapon with them
and leaves their armor and accessory to the others. `party_member_join` sets its flags even
when the party's four places are full, so the page never asks it to then, and it never takes
out the last member. Right gives a character the experience their next level needs
(`party_member_set_experience` with the threshold from the growth tables), which rolls the
new stats, HP and MP as a battle's level-up does, drawing from the game's random numbers as
that does. Heal sets each member's HP and MP to their maximum, as an inn does.

A change is queued when it is pressed and made at the VI frame boundary, between two of the
game's frames, and only on the field or the world map with nothing else holding the values:
not in a battle (main mode 7, which copies the party into its own records), a ship battle
(route 500 and up), the game's menu (`field_menu_open`) or a shop (`shop_screen_task`). The
page shows what is in the way and changes nothing until it is gone. Each change is logged
(`skies::menu`), and the pages read controller 1 as the rest of the menu does, so a recorded
session replays them.

Names are the game's own, in the chosen language, converted to UTF-8 as the dialogue log
converts them; Japanese names need the log's font (`--dialogue-log`), without which they
show as boxes.

## Rates

How often random battles come, and what a won battle gives, each from the console's
1x (the default) down to a quarter or off and up to four times
(`src/features/cheats/rates.c`):

| Flag | Rate | Values |
| --- | --- | --- |
| `--encounter-rate <r>[,<r>]` | Random battles on foot (and, after a comma, on the world map; one value sets both) | 0.25 to 4 |
| `--exp-rate <r>` | Experience, on foot and in ship battles | off, 0.25 to 4 |
| `--gold-rate <r>` | Gold, on foot and in ship battles | off, 0.25 to 4 |
| `--magic-exp-rate <r>` | Magic experience (Moon Stone experience) | off, 0.25 to 4 |
| `--hold-b-skips-battles` | No random battle starts while B is held on controller 1 | |

A rate is a multiple of a quarter, written `0.5` or `2x`. The launcher offers 1/4x (for
battles) or None (for rewards), 1/2x, As written, 2x, 3x and 4x under Gameplay, and the
cheats menu's second page steps through the same presets during play. Random battles
turned off on the first page stay off whatever their rate.

**Encounters.** The scheduler (`encounter_scheduler_step`,
[game/random-encounters.md](game/random-encounters.md)) counts the frames the player has
moved in an encounter zone since the last battle, and starts one when a draw from 0 to
100 comes under `(counter - 30) × rate / 28800`. The chance grows with the counter, so
multiplying the zone's rate by k would bring battles only √k times as often (4x the
rate, half the distance). The setting instead steps the counter by k each moving frame
(a quarter step is carried to the next frame) and multiplies the threshold by k. The
chance after n moving frames is then the console's after k × n, so the distance to each
battle, the 30-frame grace and the step at 480 frames included, is the console's divided
by k: 2x is twice as many battles for the same walk. A held B (`--hold-b-skips-battles`)
steps the counter by 0 and multiplies by 0, so no battle starts and the clock carries on
from where it stopped when B is let go. The game still draws its random number on those
frames, as it does at 1x.

**Rewards.** On foot, `battle_phase_victory_results` scales each member's share of the
experience, the gold and the battle's level (the magic experience: each active member
gains it in the element of every active member's Moon Stone, twice in their own) before
the results screen shows them; in a ship battle, `ship_battle_apply_result` scales each
member's experience and the money. Values round to the nearest whole point, and the
game's caps (99,999,999 experience and gold) still apply.

At 1x every hook returns the value the game would have used (a step of 1, a factor of
1.0, the reward itself), so a session recorded without these flags replays exactly.
Each change made in the menu is logged (`skies::menu`), and the flags are in `argsN.txt`
with the rest, so a recording replays its rates too.

Checked on the Mac (2026-11-24, macOS release build of 36deead): `opening` and `s35`
replayed exactly as on main with no rate flag. On session 40's dungeon from frame 43,000
(20,000 frames, `--easy-battles`) the moving frames per battle were 8,097, 1,981, 1,078 and
630 at 1/4x, 1x, 2x and 4x, within 3% of 1/k at 1x to 4x once the frames each battle's
aftermath takes are set aside, and the world-map sail from 31,100 went the same way. With
the rates set on the menu at the stretch's start (a flag would also scale the battles the
replay passes on the way, the development notes), the first battle gave 3x the gold,
2x Vyse's experience and 4x the magic experience, as the results screen showed; Anguila
(s35, a ship battle) gave 3x the gold and 2x the experience. With B held, 19,500 frames
of walking at 4x met no battle; on the world map B does nothing else to the ship.

A mod can change rates where the setting can't: an area's own encounter rates and
formations are its `encounter_rates { ... }` call, and an enemy's experience and gold
are in its `stats` ([enemy-scripts.md](enemy-scripts.md)). The setting multiplies
whatever the scripts give.

## Format

One write per line. `#` starts a comment and blank lines are ignored.

```
FRAME[-LAST|+] SIZE ADDRESS VALUE
```

- **FRAME** (decimal) is a presented frame, counted the way `--press` and `--capture`
  count them (`skies_vi_frames`). The write happens at the VI frame boundary right
  after frame FRAME is presented, before the retrace callbacks and the game's next
  frame run. So the frame logic that sees a `--press` at FRAME also sees the write.
  Frame 0 is before the game's `main` runs. A plain FRAME writes once. `FRAME-LAST`
  writes every frame from FRAME to LAST inclusive, and `FRAME+` writes every frame
  from FRAME on.
- **SIZE** is 8, 16 or 32 (bits).
- **ADDRESS** takes one of three forms:
  - `0x80xxxxxx` (hex, `0x` optional) is the console's address in the retail data,
    as Dolphin and Action Replay codes use it.
  - `[POINTER]+OFFSET` is OFFSET bytes past what the retail pointer at address
    POINTER points to (`[0x80309DE4]+0x14`). The pointer is read when the write is
    made. Use this form for heap records.
  - `0x90xxxxxx` is the port's own MEM1, with no console counterpart.
- **VALUE** (hex, `0x` optional) is the value as the game reads it, at SIZE bits. Written `|VALUE`, the
  write sets VALUE's bits and keeps the others (a flag in a word of flags); written
  `&~VALUE`, it clears them and keeps the others. Written `?`, nothing is written: the value is logged at the first
  frame of the range and again whenever it changes, for watching a flag or counter
  while a run plays.

Writes due at the same frame are made in file order. Under `--fast`, every run makes
each write at the same point, so the game state still repeats exactly.

```
# Party gold: lbl_8030B7F4 + 0x34C (fn_8006F4B0 adds each battle's gold to it).
8000 32 0x8030BB40 0x00012345
# Vyse's HP in the first battle: member 0 (lbl_80309DE4[0]), s32 at +0x14.
8800-9100 32 [0x80309DE4]+0x14 0x2A
```

### Action Replay lines

A line of two 8-digit hex words is a decrypted ("raw") Action Replay code, as
Dolphin's cheat manager shows it. It applies every frame from frame 0, as an enabled
code does. A line that starts with `$` (a code's name in Dolphin's game INI) is
skipped, so a code can be pasted along with its name. The address is
`0x80000000 | (first word & 0x01FFFFFF)`; the low bit of the first byte is address
bit 24. These code types are supported, with the same semantics as Dolphin's
`ActionReplay.cpp`:

| Code | Writes |
| --- | --- |
| `00xxxxxx NNNNNNyy` (or `01`) | byte `yy` to N + 1 consecutive bytes from the address |
| `02xxxxxx NNNNyyyy` (or `03`) | halfword `yyyy` to N + 1 consecutive halfwords |
| `04xxxxxx yyyyyyyy` (or `05`) | word `yyyyyyyy` |
| `40xxxxxx OOOOOOyy` (or `41`) | byte `yy` at the pointer stored at the address, plus O |
| `42xxxxxx OOOOyyyy` (or `43`) | halfword `yyyy` at the pointer plus 2 × O |
| `44xxxxxx yyyyyyyy` (or `45`) | word `yyyyyyyy` at the pointer |

Any other line stops the run with an error that names it. That covers zero codes
(`00000000 ...`: end of list, master code and conditional control), float writes
(`06`/`07`), increments (`8x`), conditionals (every other type) and encrypted codes
(`XXXX-XXXX-XXXXX`, which must be decrypted in Dolphin first).

## What can be addressed

The port keeps the game's data in host byte order and gives records that hold
pointers their own host layouts (decisions 0005 and 0008). So a write cannot simply
store four big-endian bytes. The port places each retail byte the write covers where
it keeps that byte, and stores the value in the game's view.

1. **Retail data in a symbol laid out on its own** (listed under `symbols` in
   `config/retail_data.json`). The symbol's ops map each retail offset to a host
   offset. A byte inside a swapped scalar (`h`, `w`, `d`) lands at its host-order
   position, and a byte op (`b`) stays in place. Two kinds of byte can't be set by
   retail address, and either one stops the run with an error naming the symbol and
   offset:
   - a byte of a retail pointer (`p`), where the host keeps an 8-byte host pointer;
   - a byte that no op describes.
2. **Initialized retail data in the image** (`.data`, `.rodata`, `.sdata`,
   `.sdata2`). A byte inside a scalar that the swap program swapped lands at its
   host-order position. A byte that no declaration makes wider than a byte stays
   big-endian, as on the console.
3. **Zero-initialized retail data in the image** (`.bss`, `.sbss`, `.sbss2`). No swap
   describes this data; the game's own stores put each scalar in host order at the
   width they use. The port treats the write as one scalar of its own size and stores
   it in host order. That is right when the game reads the field at the write's size
   (gold, an HP word, a flag byte). A 32-bit write over four byte-sized fields stores
   them reversed, so write such fields one byte at a time.
4. **Heap records, through a pointer** (`[POINTER]+OFFSET`, or AR codes `40` to `45`).
   POINTER must be a pointer or word slot in the retail data: a `p` element of a
   symbol laid out on its own (a host pointer), or a 32-bit slot holding a guest or
   retail address (decision 0008). When the write is made, the port reads the
   pointer, adds OFFSET, and stores the value in host order at the write's size,
   within the port's MEM1. If the pointer is NULL, or the result lies outside MEM1,
   that frame's write is skipped with a warning (logged once per entry).

   This form is only for records that keep retail's layout on the host, because
   OFFSET is a retail offset. Decision 0010 lists the battle records that do: the
   battle member (0x114 bytes, `lbl_80309DE4[i]`, where the config pointer at +0x110
   is a guest address), the battle globals `lbl_8030A10C`, the battle state (0x29C)
   and the STD and resource records. Records with host layouts move their fields,
   so a retail offset can land on the wrong field: the battle object past +0x4C and
   the private battle payloads (decision 0010), and the field actors and menu objects
   (decisions 0009 and 0012).

   A pointer write goes wherever the pointer points, as an Action Replay code's does.
   After a battle, a member pointer may still point to a freed block, so limit
   entries to the battle with `FRAME-LAST`, or use a single FRAME.
5. **A raw retail heap address** (`0x80xxxxxx` past the retail data, up to
   `0x817FFFFF`). This form is refused, because the port's heap doesn't mirror the
   console's. In Dolphin the arena starts at 0x8035D4E0 (`lbl_803476C8` after
   `OSInit`). In the port, aurora's arena starts 0x4000 into MEM1 (guest
   0x90004000), and `fn_801DC62C` carves the game heaps at twice retail's size (host
   objects are larger). So a retail heap address names nothing in particular on the
   port. To write a heap object, address it through the pointer that holds it.
   Addresses below the retail data (the OS globals and the game's code) are refused
   too.
6. **The port's MEM1 by guest address** (`0x90000000` plus an offset) is written in
   host order at the write's size. It has no console counterpart. Use it for an
   object found in the port: lldb shows a host pointer, and `skies_guest_address`
   converts it. MEM1 only exists once the game's `OSInit` runs, so a write at frame 0
   does nothing.

The port finds errors before the game starts: it parses the file before the disc
opens, and places every retail address once the retail data is loaded. It logs each
write once at debug level, the first time it makes it: the frame, size, address and
value, plus the resolved guest address for a pointer write.

## Mirroring a Dolphin write

To set a battle record from Dolphin's view, find the retail pointer that holds the
record and take the field's offset from the decomp. For example, battle member `i`
is `lbl_80309DE4[i]`, at retail address `0x80309DE4 + 4 * i`, and its HP is the s32 at
+0x14 (`fn_8006AFD0`). If Dolphin shows a member at address A, the offset is A minus
`*(0x80309DE4 + 4 * i)`. A one-off write is the automation service's `write_memory`,
made while Dolphin is paused at the matching frame (`tools/oracle/oracle.py write`
pauses, writes and resumes). It takes the same address forms, and the value as
big-endian bytes, as the console stores them:

```
python3 tools/oracle/oracle.py write 8030BB40 00012345              # gold = 0x12345
python3 tools/oracle/oracle.py write '[80309DE4]+14' 0000002A       # member 0's HP = 42
```

An entry that repeats (`FRAME-LAST`, `FRAME+`) works best as an Action Replay code
in Dolphin. Write `04` plus the address's low 24 bits, then the value
(`0430BB40 00012345`), or `44` for a word written through a pointer. Enter it in the
game's properties (Action Replay tab) or under `[ActionReplay]` in `GEAE8P.ini`, with
"Enable Cheats" on. The same line in a `--cheat` file does the same thing in the
port. An AR code writes from boot, so it matches `0+` rather than a later FRAME.

The port's frame numbers aren't exactly Dolphin's. Around a scene change, the port's
frame N can be Dolphin's N + 1 (the development notes, "Align a pose difference by
content"). To mirror a one-off write at a battle's start, make it on a frame after
both runs have created the battle's members, during the battle's opening camera. On
the opening route (`tools/routes/opening-second-battle.txt`, `--fast`), the first
battle's members exist from frame 8903 and the first command menu is up by 9050. A
range entry such as `8700-9100` warns once while the pointer is NULL and then writes;
its debug log line names the first frame it wrote.

A cheat file can sit beside the route it belongs to: `tools/routes/opening-antonio-battle.cheat`
sets Antonio's HP once at 28500 on `opening-antonio-battle.txt`. In that battle he is
member 4 (`[0x80309DF4]`); Dolphin showed the member's config naming him and HP 565 of
565 at +0x14 before the write.
