# Modding enemies

A mod changes how enemies fight, what they are made of and where they turn up, with Lua
files in a folder of its own. It never touches the files converted from your disc, so
turning a mod off is removing its folder (or its line in `load_order.txt`).

How the scripts are made from the disc and proven to play as the disc does is in
[../enemy-scripts.md](../enemy-scripts.md). What a script can ask and do is in
[enemy-api.md](enemy-api.md) (on foot) and [ship-api.md](ship-api.md) (ship battles), and
every stats field is in [tables.md](tables.md) under `enemy`.

## The folder

    <dir>/
      retail/                 what --extract-scripts wrote from your disc (never share it)
        battle/epevent.lua
        field/a000a_ep.lua
        names/items.lua ...
      mods/
        load_order.txt        optional: which mods load, in order
        drill_sergeant/       one folder per mod
          patches.lua
        harder_bosses/
          battle/ebinit013.lua
          tables/enemy_ships.lua  data tables too (../game-tables.md, "In a mod")
          rules.lua               numbers of the game's code (rules.md)
        pink_village/
          files/field/a002a.mld   a whole disc file in its place (files.md)
        my_isle/
          islands.lua             islands of its own on the world map (islands.md)

`<dir>` is the port's own scripts folder (`~/Library/Application Support/Skies
Eternal/scripts` on the Mac; [../enemy-scripts.md](../enemy-scripts.md) has the others),
which the game fills from your disc on its first run and reads by default, so a mod in its
`mods/` folder plays with no flag. `--scripts <dir>` uses another folder:

    skies-eternal --disc <disc> --scripts ~/skies-scripts --save-anywhere

The log names each mod as it loads (`mod 1 of 2: drill_sergeant`) and ends with a count:
`... and its mods: 183 enemy programs, 346 enemy stats, ...; 2 mods, 1 patches`.

## Load order

`mods/load_order.txt` lists mod folders, one a line; blank lines and lines starting with
`#` are skipped, and a name with no folder is reported and skipped. Without the file,
every folder in `mods/` loads in name order, except names starting with `.` or `_` (so
renaming a mod `_drill_sergeant` turns it off). Up to 64 mods load, each with a folder
name under 64 characters; one past either limit is reported by name in the log and
skipped.

**A later mod wins.** When two mods change the same thing, the one further down the list
is what you get.

## Three ways to change an enemy

### 1. Replace a file

A mod file at the same path as a retail file (`battle/ebinit013.lua`) is loaded in its
place; the retail file is not loaded at all. When several mods have that path, only the
last one's loads. Start from a copy of the retail file and edit it. This suits a mod that
rewrites a whole boss fight.

Because the copy started from your disc, a replaced file is retail data too: share the
changes, not the file.

### 2. Define again

Any other `.lua` file in a mod loads after all the retail files, and what it defines
replaces what the retail files defined for the same `source`: an `enemy { ... }` with the
same `source.program` replaces that program's `ai`, one with the same `source.record`
replaces that record's `stats`, and a `formations { ... }` (or `encounter_rates`,
`event_battles`) with the same `source.block` replaces that list. Mod files with the
same name in different mods all load (each mod's own `patches.lua`).

Those `source` fingerprints come from your disc, so this way is for your own files; a
mod you share uses patches.

### 3. Patch

A patch changes the fields it names and nothing else, and names its target by file and
number instead of by fingerprint, so a patch file carries no retail data and two mods can
change different enemies of one file without colliding:

```lua
-- (made up)
patch.enemy(files.battle.ebinit013, 0, {
  stats = { hp = 4000, drops = { { chance = 100, count = 1, item = items.moonberry } } },
  ai = function(self, battle, party, enemies)
    if self.hp_at_most(1/2) then return attack(target.party_least_hp()) end
    return attack(target.random_party())
  end,
})

patch.formations(files.field.a000a_ep, { [3] = { enemies = { 0, 0, 1 } } })
patch.encounter_rates(files.field.a000a_rates, { [1] = { rate = 0 } })
patch.event_battles(files.battle.epevent, { [5] = { formation = 2 } })
```

- **`files.<folder>.<name>`** names a retail file (`files.battle.ebinit013` is
  `battle/ebinit013.lua`). It is a constant like `moves.x`: a misspelt one is an error when
  the file loads, naming the closest files. There are no quoted file names.
- **`patch.enemy(file, id, { stats = ..., ai = ... })`**: `id` is the enemy's `source.id`
  in that file. Either key may be left out.
  - `stats` is written after the enemy's own stats, so a field it leaves out keeps the
    value before it. Lists work by position: `drops = { [2] = { chance = 0 } }` changes the
    second drop row only. The names are those of the `enemy` layout in
    [tables.md](tables.md), and a value that does not fit its field is refused with the
    field named.
  - `ai` replaces the ai of the enemy's **program**. Records share programs (every copy
    of a soldier usually has the same one), so every enemy with that program plays the
    new ai, in every file.
  - `own_ai` (in place of `ai`) is the ai of this enemy alone: the other enemies with its
    program keep theirs. Use it when one boss of a family should fight differently from
    the rest.
  - `round_begins` (beside an `own_ai`) is played as each round begins, before the party
    chooses: [Phases](#phases).
  - `stats` and `own_ai` reach the enemy's own records, and any record the disc holds byte
    for byte the same in another file **of the same kind**: the battle files
    (`battle/ecinit*`, `battle/ebinit*`), the story battles' `battle/epevent`, and the
    field maps' `.enp` files are three kinds. So a story battle's enemy in `epevent` and
    its copy on a field map, the same bytes on the disc, are patched apart.
  - A fourth argument narrows a patch to its own file: `{ here = true }` patches `stats`
    and `own_ai` for the enemy where this file loads it (a field map's random battles, or
    a battle file), and not its byte-for-byte copies in other files of its kind. The world map (`files.field.a099a_ep`) holds
    one block of battles per region: `{ block = n }` patches the enemy in the file's nth
    block alone (counted from 1). `ai` cannot be narrowed, since it belongs to the program
    every copy shares: give `own_ai`.
- **`patch.formations`, `patch.encounter_rates`, `patch.event_battles`**: the file and a
  list by number, as the retail file writes it (`[0]` onwards for formations and event
  rows, routes `[1]` to `[8]`; a mod's own event rows are 256 to 319, below). An entry's fields left out keep their values; the lists
  whose unused end is left out on the disc (a formation's `enemies`, a route's
  `choices`) are written whole, so give every entry you want.
  `patch.formations` takes `{ block = n }` as its third argument, to change one block of
  the world map's battles and leave the others.
- Patches apply after every file has loaded, in load order (a later mod's patch is
  written after an earlier one's), so a patch also applies over a file a mod replaced.
- A patch whose file or enemy does not exist is reported with its line and skipped; the
  rest of the mod still loads.

## Phases

The disc's programs ask about HP only at 1/2, 1/4 and 1/10, and an enemy's element
ratings are fixed by its stats. Six additions of the fork's own, which no disc program
has, let a boss change as the battle goes:

- **`self.hp_percent()`**: the enemy's HP as a whole percent of its maximum, 0 to 100.
- **`self.set_elements(green, red, purple, blue, yellow, silver)`**, or
  `self.set_elements({ ... })`: its six element ratings from now on, in the order and
  scale of `stats.elements` (10 normal, lower resists, higher is weak). The live ratings
  the damage reads change, and so does the base they are rebuilt from.
- **`self.show_part(number, shown)`**: shows a part of the enemy's own model, or hides it, from
  now on. The number (0 to 127) counts the nodes of the model's tree from the root, 0, a node's
  children before what comes after it. Hiding a part does not hide its children. Every enemy of
  a battle has its own copy of the tree, so two of one kind do not share it, and a new battle
  starts with the model as the file has it. A number the model does not have does nothing. It is
  for a sign the player can read on the enemy: the bundled `twin_dragon_pagoda`'s Utsusemi shows
  the moon she turns away in her mirror ([models.md](models.md), "Parts that come and go").
- **`party.count_with_status(bits)`**: how many of the party stand with any of these status bits
  (0x200 silence, 0x400 sleep, 0x800 confusion). The disc's tests ask about three bits alone, none
  of them sleep or confusion.
- **`target.random_party_with_status(bit)`**: one of the party who has this status, picked at
  random; one bit at a time. With nobody under it the pick is any of the party, as it is when the
  disc's `random_party_without_status` finds nobody, so ask `party.count_with_status` first. The
  bundled `twin_dragon_pagoda`'s Shirasagi strikes whoever still sleeps from her song with it.
- **`round_begins = function(self, battle, party, enemies)`**, in the same patch as an
  `own_ai`: played as each round begins, the first one included, for as long as the enemy
  stands. It may ask whatever an ai asks. What it returns is not looked at.

```lua
-- (made up)
patch.enemy(files.battle.epevent, 12, {
  round_begins = function(self, battle, party, enemies)
    if self.hp_percent() >= 50 then
      self.set_elements(10, 10, 10, 3, 10, 3)  -- shrugs off blue and silver
    else
      self.set_elements(15, 3, 10, 10, 3, 15)  -- now red and yellow
    end
  end,
  own_ai = function(self, battle, party, enemies)
    return attack(target.random_party())
  end,
})
```

Set ratings in `round_begins` when the player is meant to read them. It comes before the
party chooses its commands, so the second screen's element chips, which show the live
ratings, show the ones the round will be played by. An `ai` or `own_ai` is too late for
that: **the enemies are all asked together, once the party has chosen and before anyone
acts.** Ratings set there hold for a round whose commands were chosen by the old ones, and
the chips tell of them a round late.

`round_begins` is also played for an enemy that will not be asked for a command: one asleep
or confused, or any enemy in a round the party takes for itself with a crew special or a
first strike. An error in it is logged, and the disc's program has the enemy from then on, as
with an `own_ai`.

The bundled `twin_dragon_pagoda` mod sets its guardians' ratings this way. `sky_sanctum`'s
Aether Warden sets its own in `own_ai`.

With `--live-battles` ([../live-battles.md](../live-battles.md)) a round is the time between
two bells. `round_begins` is played as the bell rings. An enemy may be asked more than once before
the next bell, or not at all, and a move it has chosen may come after the bell.
`self.used_move_this_round()` differs there too. In a classic battle it tells of the round
just over, whichever function asks. In a live one that is so in `round_begins` only: `own_ai`
hears of the time since the bell. So a rule such as "no move two rounds running" asks in both:

```lua
-- (made up)
local moved = false
patch.enemy(files.battle.epevent, 12, {
  round_begins = function(self, battle, party, enemies)
    moved = self.used_move_this_round()
  end,
  own_ai = function(self, battle, party, enemies)
    if moved or self.used_move_this_round() then return attack(target.random_party()) end
    return move(moves.tackle, target.random_party())
  end,
})
```

(A spell leaves a mark of its own, `self.cast_magic_this_round()`, which starts afresh at the
same moment.)

### What an enemy remembers

A count of its turns, or a blow it has wound up, can sit in a variable of the script. **A
script's variables outlive the battle**: the next fight in the same session starts with what
the last one left. Forget them in the first round's `round_begins`. The first round's `own_ai`
is not enough, since the enemies are not asked in a round that begins with a crew special:

```lua
-- (made up)
local wound_up = false
patch.enemy(files.battle.epevent, 12, {
  round_begins = function(self, battle, party, enemies)
    if battle.round_is(1) then wound_up = false end   -- a new battle
  end,
  own_ai = function(self, battle, party, enemies)
    if wound_up then
      wound_up = false
      return move(moves.thunder_of_fury, target.random_party())
    end
    wound_up = true
    return guard()
  end,
})
```

Two enemies that play one function share its variables. `tests/scripting/pagoda_fights_tests.c`
plays the pagoda's fights this way, one battle after another.

## New story-battle enemies

A story battle's row names its enemies by their ids in `battle/epevent`, and the disc's
rows use nearly every id it has. `copy_of` adds an enemy under an id the file lacks, as
a copy of one it has:

```lua
-- (made up)
patch.enemy(files.battle.epevent, 203, {
  copy_of = 12,            -- starts as enemy 12: its model, stats and program
  stats = { hp = 9000 },
  own_ai = function(self, battle, party, enemies) return attack(target.random_party()) end,
})
patch.event_battles(files.battle.epevent, { [251] = { slots = { ..., { kind = 203, x = 5, y = 2 } } } })
```

- The id is 0 to 254, one `battle/epevent` does not hold already. The table has 200
  entries and the disc uses about 146, and the mods may add up to 32 enemies.
- The copy starts as the source is after the mods' patches to it. Its own `stats` and
  `own_ai` reach the copy alone. `ai` belongs to the program the copy shares with its
  source, so a copy takes `own_ai`, and `here` and `block` do not apply to it.
- The battle names an enemy's model, its motions and its effects by its id, so the
  fork gives a copy its source's: it looks like the source and has its name. The id
  questions of the enemy AI (another enemy's kind) see the source's id too.
- `model = 300` beside `copy_of` gives the copy **a model of its own**: a number from 200
  to 999 (the disc's end at 126), and three files in the mod's `files/bchara/`:
  `mg300.mld` (the model with its motions), `mg300.std` (which motion each action plays)
  and `mg3000.std` (the scenes of its actions). [models.md](models.md), "A new enemy's
  model", says what each must hold. The copy keeps its source's voices, its battle's music
  and the AI's questions about its id. When one of the files is missing the log says which,
  and the copy wears its source's model.
- **A copy does only what its source's program does.** Its model has the motions and
  effects of those actions alone, attacks and guards included: an enemy whose program
  never attacks cannot `attack()`, and a spell or move its program never uses stalls the
  battle when it is chosen. Read the source's `ai` in the extracted
  `retail/battle/epevent.lua` and keep to its actions. With a `model` of its own it does
  what its own files hold.
- A later `patch.enemy` on the new id (without `copy_of`) patches the copy too. Two
  patches making one id a copy of different enemies are an error.
- The source is an enemy the file holds: a copy of another copy, or of an id the file
  lacks, is reported when the mods load and adds nothing.
- The copies are added to the file when it loads for a story battle, so the game's own
  rows never see them. A copy that cannot be added (refused when the mods load, or its
  source missing or the table full when the file loads) is reported in the log, and a row
  that names it loses that enemy, its slot emptied as the rows' unused ones are, since the
  battle would otherwise start an enemy with no record and no model:

      skies::scripts: epevent.evp: story battle 251 loses enemy 204 (slot 5): a mod's copy_of did not add it

  The bundled `sky_sanctum` mod's Astral Trial adds five.

## Stats that follow the story

A patch's `stats` can be a function instead of a table. The function is called each time
the game loads the file the record is in (`battle/epevent` for every story battle, a boss
file for its battle, a map's encounters as the map loads), with the game's state, and
returns the table of stats to write:

```lua
-- (made up)
patch.enemy(files.battle.epevent, 203, {
  copy_of = 154,
  stats = function(game)
    local level = math.max(20, game.party_level())
    return { hp = 400 * level, stats = { level, 3 * level, 3 * level, 15, 4 * level } }
  end,
})
```

`game` (a global too, which an `ai` may read as the battle runs) answers:

| Call | Answer |
| --- | --- |
| `game.flag(n)` | event flag `n` (0 to 0xFFFF), 0 or 1: what a field script's `flag(flags.fNNNN)` reads |
| `game.byte(i)` | the scripts' byte `i` (0 to 0x11F), signed: a field script's `byte.bN` |
| `game.level(m)` | the level of member `m`, `member.vyse` (0) to `member.gilder` (5) |
| `game.party()` | the members in the party's four slots, in slot order, as `member.*` numbers |
| `game.party_level()` | the party's average level, rounded down; 0 with nobody |

So a battle can follow the story (`game.flag` of a story stage), a field script's choice
(a flag it sets before `request_battle`) or the party. When nothing has loaded a game
(the checks that run as the mods load), every flag and byte is 0 and every level 0, and
the function must still return a table. An error in the function, or an answer that is
not a table, is reported once with the file and record, and the record keeps the disc's
stats for the rest of the session, as with any stats patch that fails. A record's patches
apply in their order, a table's and a function's alike.

The bundled `sky_sanctum` mod's Six-Moon Ring works out every echo's HP, stats and
experience this way, from the trial the arena's altar set and the party's level.

## A battle for the party you have

A story battle's first four slots name the party members who fight it, and the disc's
rows name them by number, which suits a battle at one place in the story. A mod's row
that may be fought at any point can name kind 254 in those slots instead: when the
battle loads, the fork puts the party's member of the same slot there (slot 0 the
party's first member, slot 1 its second, and so on), and empties the slot when the party
has nobody there, as the rows' unused slots are. The `x` and `y` stay the row's.

```lua
-- (made up)
patch.event_battles(files.battle.epevent, {
  [247] = {
    group = 12,
    slots = {
      { kind = 254, x = 4, y = 8 }, { kind = 254, x = 6, y = 8 },
      { kind = 254, x = 3, y = 7 }, { kind = 254, x = 7, y = 7 },
      { kind = 41, x = 5, y = 2 },
      -- ... the other six slots, kind 255
    },
    formation = 242, event_04 = 1, event_05 = 1,
  },
})
```

Kind 254 means the party only in slots 0 to 3; in the enemies' slots it is enemy 254.

### Story battles of your own: rows 256 to 319

The disc's list has 256 story battles (0 to 255) and its own fights use 0 to 246, so only
nine were free, and the mods here use them all. The fork adds 64 more, **256 to 319**, that
belong to no disc battle (fork, docs/crewless-ship.md). They are written and asked for like
any other:

```lua
-- (made up) in the mod's enemies.lua
patch.event_battles(files.battle.epevent, {
  [256] = { group = 12, slots = { ... }, formation = 242, event_04 = 1, event_05 = 1 },
})
```

```lua
-- and in the room's script: story battle 256 at stage 21
request_battle(1, 256, 21, 3)
```

- Nothing is there to start from, so give all eleven `slots` and every field. What a row
  leaves out is empty (255, or -1).
- A row can be a function of `game` and take the options below, as the others can.
- Two mods that write the same number write over each other, the later one last. Say in the
  mod's README which numbers it uses.
- A battle no mod wrote (its file failed to load, say) has nobody in it: it ends at once, as
  won, with a line in the log (`story battle 300 is not on the disc and no mod wrote it`).
- The disc's own list, `retail/battle/epevent.lua`, still ends at 255, and only
  `patch.event_battles` can name the new ones.

On the Thor (2026-12-28) a test mod's battles 256 (one enemy) and 319 (a function, two
enemies) were asked for from the pagoda's summit and fought, and 300, which nobody wrote,
was over at once.

### A row that changes with the story, and enemies that come back

Fork additions (bmfrench89/skies-eternal, docs/twin-dragon-pagoda.md slice 2):

- **A row may be a function of `game`**, as an enemy's stats may. The game writes
  `epevent.evp`'s rows each time a story battle loads the file, so the function is called
  then, and the table it returns is written; `nil` leaves the row as it is. One row can
  then serve several fights: the room's script sets a flag before `request_battle` and
  the row's function picks the fight by it. A function that fails, or returns something
  other than a table or `nil`, leaves its row as it was and is reported in the log
  (`epevent.evp: rows [255]: its function: ...`); the other rows and mods still apply.

  ```lua
  -- (made up) one row, two fights, chosen by the room's flag
  patch.event_battles(files.battle.epevent, {
    [255] = function(game)
      if game.flag(0xD20) == 1 then return { slots = { ... } } end
      if game.flag(0xD21) == 1 then return { slots = { ... } } end
    end,
  })
  ```

- **A fallen enemy's slot can be filled again.** On the disc a summon takes an empty
  enemy slot only, and an enemy that falls keeps its slot for the rest of the battle, so
  nothing can call it back. A row written with `summons_fill_fallen = true` (an option of
  the row, beside its fields) changes that for its battle: the slot of an enemy that fell
  counts as empty, `battle.room_to_summon()` says so, and a summon move puts its enemy
  there, new and at full strength. It stands on the square the row gives that slot, or, when
  somebody is on it, on a free one at random, as every summoned enemy of the disc does. The slots are tried in order, so a fallen slot before an
  empty one is taken first. Every other battle, the disc's and the rows mods change
  without the option (Hard Mode's and Maeson's), summons as it always did. A value other
  than `true` or `false` is an error, as a bad field is.

  ```lua
  -- (made up) a boss whose two guards come back after they fall
  patch.event_battles(files.battle.epevent, {
    [255] = { slots = { ... }, summons_fill_fallen = true },
  })
  ```

  On the Thor a test row put a one-HP Bodyguard (248) first, Daikokuya (193) and the
  other Bodyguard after him, and gave Daikokuya an `own_ai` that calls a Bodyguard
  (`bodyguard_282`) whenever there is room. A call filled the empty slot 7 first; when the
  front Bodyguard fell, the next call put a new one in slot 4, ahead of the empty slots,
  and the log said `story battle 255: enemy 248 takes the slot of the one that fell (slot 4)`.

- **A summoned enemy can come weakened.** `summons_hp = 40`, another option of the row, has
  every enemy summoned in its battle come with 40 in a hundred of its HP, its most HP
  unchanged: one that is called back from the dead need not be beaten in full a second time.
  A whole number from 1 to 100; anything else is the row's error. Without it a summoned enemy
  is at full strength, as on the disc.

- **A summon can bring the mod's own copy of an enemy.** The summon moves belong to the
  disc and name their enemy (Daikokuya's Bodyguard brings enemy 248) in every battle, so
  a mod's fight would summon the disc's enemy with the disc's stats and program. A row
  written with `summon_instead = { [summoned] = instead }` (an option of the row, beside
  its fields, for `event_battles` rows only) changes that for its battle: a summon of
  enemy `summoned` brings enemy `instead`. Both are enemy ids, 0 to 254, and a row has at
  most 8 pairs; anything else is that row's error, as a bad `summons_fill_fallen` is. The
  log says `story battle 255: a summon of enemy 248 brings enemy 205 (summon_instead)`
  each time it applies. The disc's battles, and rows without the option, are unchanged.
  If `instead` is not in the file (its `copy_of` failed and was left out), the summon
  brings the original enemy.

  ```lua
  -- (made up) enemy 205 is the mod's own Bodyguard, with its own stats and program;
  -- in this fight Daikokuya's Bodyguard summons bring it, not the disc's 248
  patch.enemy(files.battle.epevent, 205, {
    copy_of = 248,
    stats = { hp = 900 },
    own_ai = function(self, battle, party, enemies) return attack(target.random_party()) end,
  })
  patch.event_battles(files.battle.epevent, {
    [255] = { slots = { ... }, summon_instead = { [248] = 205 } },
  })
  ```

  Enemy 205 looks like 248 (a copy is drawn with its source's model) and can only do what
  248's program does, as any copy. It counts like any other enemy in `enemies.count_is` and
  `enemies.count_at_most`. Called into the slot of an enemy that fell, it acts from the next
  round on, since the round's turns were settled before it came.

## Ship battles

A ship-battle rule file in `ships/` can be replaced (a mod's `ships/r530a.lua`) or
defined again (a mod's `ship_ai { source = { program = ... } }` with the retail file's
fingerprint); there are no ship patches yet.

## When something is wrong

A file that does not load (a syntax error, a misspelt name or field) is reported with its
path and line, and what it would have defined is left as the disc has it. So is a call
written with a plain number that its question does not take: `chance(26)` is reported as
`enemies.lua:136: chance takes 11, 21, 31, 41, 51, 61, 71, 81, 91, not 26` when the mods
load (likewise `battle.round_is(9)`, `self.hp_at_most(1/3)`, `self.hp_full(1)` or
`target.random_party_without_status(0x100)`). An `ai` that fails while the game runs is
reported once, and that enemy plays its disc program until the game is started again. A mod can
break itself, not the game. A number reached through a variable or worked out
(`chance(n)`, `chance(20 + 6)`) is checked only when its line runs: such an error shows
only then, so play a boss long enough for every branch and read the log.

`tools/mods/check_enemy_calls.py` finds the plain-number ones without the game: given Lua
files (with none, the bundled mods' `enemies.lua` and the example mod's `patches.lua`), it
names each call its question does not take, from `config/script_api.json`;
`tools/checks.sh` runs it on the bundled mods.

`--check-scripts` compares every decision and every loaded record with the disc's, so with
a mod that changes something it reports the change as a difference; use it on the retail
scripts alone.

## The example mod

[example-mod/](example-mod/) holds `drill_sergeant/patches.lua` and a `load_order.txt`.
It is made up from start to finish: it turns the soldier of the first battle (enemy 0 of
`battle/epevent`) into a small boss with 300 HP, 200 gold, a sure drop of two Moonberries
and a pattern of its own (guards in round 1, picks on the healthiest at half HP, finishes
off the weakest at a quarter, and targets the hardest hitter after round 5). Copy
`drill_sergeant/` into `<dir>/mods/` and start a new game. Both soldiers of that battle
are the same record, so both become drill sergeants: on the Mac (2026-11-18) they had
300 HP each, neither acted in round 1, and the results gave 400 gold and four
Moonberries.

A stats `name` changes nothing you can see: it is the developers' Japanese label, and
the US game draws its enemy names from elsewhere (the battle still said "Soldier"). The unit tests load it over a made-up retail folder,
so it stays in step with the API.

## For developers

What each list reaches (every formation up to an .enp's first record, the eight routes, epevent's
256 event rows) and how that is checked, on made-up blocks and on the disc, is in
[coverage.md](coverage.md).

Loading is `skies_enemy_scripts_load_with_mods` (`src/features/scripting/enemy_api.c`)
and `skies_ship_scripts_load_with_mods` (`ship_api.c`); the load order is
`skies_script_mods` and the file constants `skies_script_add_file_constant`
(`scripting.c`). A patch is recorded as its file loads and resolved after the last one,
through an index of `"<path>#<id>"` and `"<path>@<kind>"` built as the files define
things. The stats and table patches are kept with the entry they reach and written, after
the base table, by `skies_enemy_stats_write` and `skies_enemy_block_write`
(`enemy_tables.c`), which the load hooks (`enemy_hook.c`) call. Stats patches and `own_ai`
are kept by the record's scope (`skies_enemy_record_scope`, `enemy_program.c`: its
fingerprint and the kind of file, which `battle_data.c` passes to the load hook). A patch
for one map or block is kept under `skies_enemy_record_scope_at`, which adds the
fingerprint of that block's formations; the hook remembers the formations last loaded and
writes a field record's general patches, then that place's (`test_placed_patches`). The hook
remembers each loaded record that has an `own_ai` by its address and its loaded bytes, and
the decision hook finds the member's record that way (by its bytes where the game copied
the block). So does `skies_enemy_round_begins`, which plays each `round_begins`; the battle's
`battle_phase_init` calls it for the first round and `battle_phase_upkeep` for each one
after (`test_round_begins`). Tests:
`test_mods` and `test_example_mod` in `tests/scripting/scripting_tests.c`, over the
made-up folders in `tests/scripting/data/modded` and `unordered`.
