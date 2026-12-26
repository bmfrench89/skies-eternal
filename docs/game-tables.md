# The game's data tables in Lua

The port can write the game's data tables from the player's own disc as Lua files, check
that those files give back every byte, and play with the tables as edited files say
([decision 0025](decisions/0025-game-tables-in-lua.md)). Every field of every table is
listed, with its type, its meaning and the code that reads it, in
[modding/tables.md](modding/tables.md), generated from `config/game_tables.json`.

The tables: weapons, armor, accessories, items, key items, ship cannons, ship
accessories, ship items, weapon effects, spells and S-moves (menus and learning), spells
and enemy moves in battle, the six characters' starting records, Vyse's titles, a
per-level pair table, crew, shops, discoveries, the party's ships, enemy ships, and from
`battle/first.lmt` the experience curve, magic grades, which grade teaches which spell,
and which Moonberry total teaches which S-move.

**Results on the disc** (2026-11-18, the codec of e2ce5fa built on its own against the
extracted disc's `main.dol` and `battle/first.lmt`): all 25 tables written (958 generated
names; 87 item names and 76 move names that records share got their number), and all 25
came back byte for byte. A patch file changed exactly the bytes it named, and a misspelt
item name was refused with the closest names. In the game (macOS release build of ebab42e):
`--extract-tables` and `--verify-tables` exit 0; their `spells` and `moves` names match
`--extract-scripts`'s; the `opening` replay with `--tables` over the unedited files compares
PASS against a plain recording (12 captures pixel-identical); with a patch file Vyse shows
777/777 HP in the first battle, the growth patch is applied each time `first.lmt` loads, and
a misspelt name stops the game at start with the file, line and closest names.

## Using it

    # Write the tables on your disc as Lua (once; again after the schema changes)
    skies-eternal --disc <disc> --extract-tables ~/skies-mods

    # Check files already there against the disc, without writing anything
    skies-eternal --disc <disc> --verify-tables ~/skies-mods

    # Play with the tables as the files say
    skies-eternal --disc <disc> --tables ~/skies-mods --save-anywhere

`--extract-tables` and `--verify-tables` read the disc, write or check, log a summary and
exit: 0 when every table came back byte for byte, 1 otherwise. They do not start the game.
They share the folder with `--extract-scripts`: both write under `<dir>/retail`, and each
loader skips the other's files.

## What extraction writes

    <dir>/retail/names/items.lua      the constant tables, from the names on your disc:
    <dir>/retail/names/spells.lua     items, spells, moves, super_moves, crew, shops,
    ...                               discoveries, enemy_ships
    <dir>/retail/tables/weapons.lua   one file per table
    <dir>/retail/tables/shops.lua
    ...

A table file looks like this (the values here are made up):

```lua
return {
weapons = {
  [items.cutlass] = {
    name = "Cutlass",
    member = member.vyse,
    sell_percent = 50,
    sort_by_kind = 1,
    sort_by_name = 12,
    effect = -1,
    price = 300,
    attack = 40,
    hit = 90,
    bonuses = {},
  },
  ...
```

Records are keyed by a constant (`items.cutlass`, `member.aika`, `moves.rock_toss`) or,
for tables whose records have no name, by number from 0. Values are numbers, texts, or
constants: an enum (`element.red`), a set of flags joined with `|`
(`who = who.vyse | who.aika`), or a reference to another record (`items.sacri_crystal`).
A value with no name is written as a number, and a name that does not exist is an error
when the file loads, with the file, the line and the closest names. Texts are Lua
strings; a byte that is not plain ASCII is written `\xNN`, and the developers' Japanese
labels in the weapon effects come out that way. Pointers (a shop's title, a discovery's
names) are kept as the addresses the disc has.

The equipment, item, ship part, magic and crew tables also give each record its
`description`, the text the menus show for it, and each spell its `ship_description`, the
line the ship battle's magic menu shows (tables version 2). The text lives outside the record, in
a list of pointers the table names in `config/game_tables.json`. A file's text is written
over the disc's own, in place, when it fits in the disc's text and the spare zeros after it
and no record that keeps the disc's text shares it (a few items are described alike).
Otherwise it goes into the text extension block the languages use (`region_text.c`, from
0x80360000, after any language's text) and that record's pointer is pointed at it, so a
text may be any length and two records that shared one on the disc each show their own.
A mod's new item (an unused record, such as weapons 0x4A to 0x4F, whose six records share
one short text) gets its description that way. In battle such a weapon looks like its
wielder's first weapon (the Corsair's Fang, weapon 0x4A in the bundled `smugglers_hollow`
mod, is Vyse's Cutlass there), and the results screen's items-won panel gives it its
wielder's icon (`level_up_panels.c`), where the disc's code would have shown Gilder's.

## Editing

A file is a patch over the disc: a record or field it leaves out keeps the disc's value.
So editing the extracted files works, and so does a file of your own beside them in
`tables/` (files load in name order, later ones over earlier ones):

```lua
-- tables/zz_my_changes.lua (made-up example)
return {
  weapons = { [items.cutlass] = { attack = 99 } },
  shops = { [shops.some_shop] = { stock = { items.sacri_crystal, items.sacrum_crystal } } },
  experience = { [member.vyse] = { levels = { [10] = 1000 } } },
}
```

- A list that has a "trailing ... left out" note in the reference (equipment bonuses, a
  shop's stock, an enemy ship's weapons and drops) is written whole: the entries you give,
  then empty ones. So `bonuses = {}` removes every bonus.
- Any other list can be given whole or by position: `levels = { [10] = 1000 }` changes
  level 10 only.
- A struct (a bonus `{ stat = stat.attack, value = 3 }`) can leave fields out; they keep
  what was there.
- A number must fit its field (an `s16` holds -32768 to 32767) and a text its bytes; the
  file is refused, with the field named, when it does not.
- `description = "..."` replaces a record's description (above):
  `items = { [items.moonberry] = { description = "Restores 20% of one ally's HP." } }`.

### In a mod

A mod in the scripts folder ([modding/enemy-scripts.md](modding/enemy-scripts.md)) can carry
table files in a `tables/` folder of its own, written the same way:

    <scripts folder>/mods/hard_mode/tables/enemy_ships.lua

They need neither `--tables` nor an extracted `tables/` folder: the game applies each mod's
`tables/` over the disc's tables, in the mods' load order (a later mod over an earlier one),
whenever the scripts are on (the default; `--no-scripts` turns them off with the rest of the
mod). With `--tables <dir>`, `<dir>/retail/tables` comes first and the mods after it. The
generated names (`items.x`, `enemy_ships.x`) come from the disc, as extraction makes them,
so a mod works on the first run too. A file that does not load stops the game at start, with
the mod's file and line, as with `--tables`. The log says `mods/hard_mode/tables: 1 table
files` for each mod and how many of the executable's tables changed.

What a change does in the game depends on the field. Fields called `value_XX` (the offset
in hex) or described as not worked out still round-trip exactly, but nobody has traced
what they do yet.

### Extra records

Some tables have room for records the disc does not have, after its own: `super_moves`
26 and 27 (magic ids 62 and 63) and `super_move_learning` 26 and 27 are free for a mod's
new S-moves, and `moves` 309 to 356 for the moves of its new enemies. A mod writes them as any
record, keyed by number:

```lua
-- mods/<mod>/tables/new_moves.lua (made-up example)
return {
  super_moves = { [26] = { name = "New Move", sp = 30, description = "A new S-move." } },
  super_move_learning = { [26] = { member = member.vyse, moonberries = 99 } },
  moves = {
    [309] = { targeting = 2, power = 300, value_1c = element.yellow, value_1d = 1 },
    [310] = { copy_of = 67, value_18 = 57 },
  },
}
```

`copy_of` starts an extra record as the disc's record of that number, before the fields beside it are
set. It is for a record whose bytes are not all worked out: move 310 here is the disc's move 67, which
calls an enemy, and calls enemy 57 instead. Only an extra record may have it, and only of a record
the disc has.

Until a mod gives them they are empty: zeros, and a learning pair with member -1, which no
one is. `--extract-tables` leaves them out (the file's first lines say how many more its
table takes) and `--verify-tables` does not check them. The port keeps them past the
game's own data: the S-moves' records and description words, and the enemies' moves, in the tables' tails
(`skies_retail_set_tail`), each description in the text extension block, and the learning
pairs in the 4 bytes after `battle/first.lmt` in the game's copy of it. This is a fork
addition (bmfrench89/skies-eternal); [new-moves.md](new-moves.md), part 2.

## How it is checked

- `tools/tables/tables.py check` (in `tools/checks.sh`): every byte of every record of
  every table belongs to exactly one field, and the tables at each symbol in the decomp's
  `symbols.txt` fill it, as those of `first.lmt` fill the file, so a mod reaches every
  record the game has ([modding/coverage.md](modding/coverage.md)).
- `tests/tables` (in `tools/checks.sh`): every table filled with random made-up bytes
  (texts with quotes and bytes past their end, NaN and subnormal floats), extracted,
  verified, loaded unchanged, then patched and checked byte by byte, plus the errors and
  the extra records (set, left out of extraction, refused past the last).
- `--verify-tables` on the disc: every byte the files carry is flipped, the files
  applied, and the disc's bytes must come back.

## How it reaches the game

`--tables` and the mods' tables load before the retail data loader runs (`src/formats/retail_data.c`).
The executable's changed tables and descriptions are written into the loader's copy of the
DOL, so the loader converts them like the disc's own; the growth tables are written into
`growth_tables_load`'s copy of `first.lmt` before it converts it; extra records (above) go to
the loader's tails and to the spare bytes after that copy. Code: `src/features/tables/`
(the codec in `tables.c` needs nothing from the game; `tables_game.c` reads the disc).

## For other loaders: one record at a time

Records the port finds elsewhere (the enemy records in the battle files) can use the same
codec. Give their layout a table entry with `"source": "records"` (no address or count, and a
`found` note saying where they are); extraction, verification and `--tables` leave it out,
and `skies_tables_layout` finds it. `tables.h` then offers, for any layout:
`skies_tables_record_to_lua` (a record's fields as `field = value,` lines),
`skies_tables_record_apply` (a Lua table over a record, as strictly as `--tables`),
`skies_tables_record_scramble` (for the byte-for-byte check), `skies_tables_install_constants`
and the generated names (`skies_tables_names_from_source` or `_from_folder`). The enemy
scripts' `stats = { ... }` is the first: the `enemy` layout ([enemy-scripts.md](enemy-scripts.md)).

Where unused space holds another byte than zero (the enemy records fill it with 0xFF), a
field takes `"fill"`: a padding field with `"fill": 255` is written out only when it is not
all 0xFF, and a text field with it is written up to its NUL when every byte after the NUL
is 0xFF, and read back as the text, a NUL and 0xFF to the end.
