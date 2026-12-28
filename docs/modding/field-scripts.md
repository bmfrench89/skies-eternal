# Field scripts in Lua

The field scripts (`field/*.sct` on the disc: cutscenes, conversations, the talk scripts of
every townsperson, ship-battle turns) can be read and edited as Lua. The port converts your
own disc's scripts to Lua once; with `--scripts`, the game compiles each script's Lua back
to the game's own instruction words when it loads the script, and the game's interpreter
runs them exactly as it runs the disc's (decision
[0024](../decisions/0024-field-scripts-compile-to-bytecode.md), design in
the development notes). The commands are listed in
[field-api.md](field-api.md); the format underneath is in
[docs/field-scripts.md](../field-scripts.md).

**Every example on this page is made up.** The converted files are your disc's data: never
commit them or share them.

## Getting the scripts, and playing them

    skies-eternal --disc <disc> --extract-scripts ~/skies-scripts
    skies-eternal --disc <disc> --verify-scripts ~/skies-scripts
    skies-eternal --disc <disc> --scripts ~/skies-scripts

`--extract-scripts` writes, next to the enemy and ship scripts, under `<dir>/retail`:

| File | What it holds |
| --- | --- |
| `events/<script>.lua` | One per `field/<script>.sct`: its entries as Lua functions |
| `text/<script>.lua` | That script's messages, by name, with the speaker apart from the line |
| `names/files.lua` | The file and resource names the scripts pass to commands (`files.<name>`) |

Each script is decompiled, compiled back and compared with the disc's in a normal form:
every instruction in address order with its operands, expression tokens and jump targets,
and messages by their text. Equal normal forms mean the interpreter does the same thing on
every path, so the check is a proof for the whole file, not for the paths a run happens to
take. All 258 scripts on the USA disc pass. `--verify-scripts` repeats the check from the
files on disk, after any edit or a new build.

With `--scripts`, `field_script_load` compiles `events/<script>.lua` (with its text table)
each time the game loads that script. The compiled script has the same instructions, but
not always the same bytes: the compiler lays out the text and the strings again, after the
code. A script whose Lua does not compile is reported with its file and line, and the
disc's script loads instead. A script with no Lua file loads from the disc.

Saves hold flags, variables and the party, not positions in a script, so a save works with
or without `--scripts`, and with an edited script.

## A script file

```lua
-- events/me900a.lua: converted from field/me900a.sct by --extract-scripts.
local text = require "text/me900a"

date(2002, 6, 14, 0)
entry_names {
  CUT1_5 = "CUT1.5",
}

function init()
  set(flags.f043F)
  if flag(flags.f0509) == 0 then
    set(flags.f0509)
  end
  sound_setup()
  return
end

-- A townsperson's talk script.
function M03026()
  available(flag(flags.f0400) == 1)
  face(obj.o3026, 2)
  say(text.M03026_1, none)
  go.later(70, function() face(party.vyse, 1) end)
  go.route_command_kind1(0, 120, 0, -40.5, 0)
  say(text.M03026_2, 1)
  return
end

function sound_setup()
  sound_effect_priority(1, 6, 0, 1)
  return
end
```

- **`function NAME()` is an entry**, under the name the game looks it up by (`init`,
  `loop`, the talk scripts `M03000` to `M06999`, the cuts' entries). A name Lua cannot
  spell is given a Lua name and listed in `entry_names { lua_name = "DISC.NAME" }`.
- **`local function L01234()`** is a piece of code no entry starts at but something jumps
  or calls into; the number is where it was in the disc's file.
- **`date(...)`** is the four header words the original compiler wrote; the game ignores
  them.
- **`local text = require "text/me900a"`** names the text table. The compiler reads it from
  `text/<script>.lua` whatever the line says.
- Every entry function ends in a way that does not run off its end: `return`, a `goto`,
  `jump(F)`, or `fall_into(F)` (below).

## Statements

| Lua | What the game does |
| --- | --- |
| `wait(30)`, `face(obj.o12, 2)` | A command (every one is in [field-api.md](field-api.md)) |
| `go.route_command_kind1(...)` | A chained command: the next command starts on the same tick. Without `go.`, a command that finishes at once ends the tick's parsing (unless its descriptor chains it, which the game decides, not the file) |
| `sound_setup()`, `go.call(sound_setup)` | Calls a function of this file and comes back (`call`); `go.call` is the chained call |
| `available(E)` | The entry's condition frame: the entry runs only while `E` holds. `available()` is a frame with no condition. An entry function that does not start with `available` gets the default frame |
| `if E then ... elseif E then ... else ... end` | `if` and `goto` instructions, in the shapes the original compiler made |
| `while E do ... end`, `break` | A loop: the test, the body and a jump back |
| `goto L` with `::L::` | A jump inside the function |
| `if not (E) then goto L end` | A conditional jump the decompiler could not turn into `if`/`while`; also `if not (E) then jump(F) end` and `jump_word(...)` |
| `jump(F)` | A jump to the start of another function of the file (no return) |
| `jump_word(0x12345)` | A jump with a raw offset word, kept as the disc has it (a few retail jumps the game swaps or that land outside the file) |
| `switch(E, 0, L1, 1, L2, default, L3)` | Jumps to the label whose tag equals `E` |
| `later(70, function() face(party.vyse, 1) end)` | Runs one command or assignment that many ticks later (`register_payload`); `go.later` is chained |
| `fall_into(F)` | Runs on into the next function of the file, which must be `F`; `fall_into(text.K)` runs on into a message frame |
| `return`, `do return end` | Ends the script (or returns from a call). `do return end` is a `return` with more code after it |
| `var.v55 = E` | Sets a variable (`set_var`); `byte.b30 = E` and `tbl.t64 = E` set the byte and float tables |
| `var.gold = var.gold - 100` | The game's compound assignment (`-=` and the like). `var.gold = (var.gold - 100)` is the same value through `=`, which the disc also uses |
| `set_byte(byte.b35 - 3)` | A setter whose expression is not an assignment: the game stores the value into the first value the expression names |

## Values

Every value is a 32-bit float to the game, as on the disc.

| Lua | Meaning |
| --- | --- |
| `flag(flags.f0509)` | A story flag's value, 0 or 1. `flags.f0509` alone is the flag's number, which `set`, `clear` and the like take |
| `var.v14`, `var.gold`, `var.title_points`, `var.hp_vyse` ... `var.hp_gilder`, `var.answer` | The script variables; the named ones are variables 0 to 7 and 9 |
| `byte.b30`, `tbl.t64` | The byte table and the float table |
| `obj.o3026` | An object's number; `party.vyse`, `party.aika`, `party.fina`, `party.drachma`, `party.enrique`, `party.gilder` are 30000 to 30005 |
| `files.a017a00_mld` | A file or resource name from `names/files.lua` |
| `text.M03026_1` | A message of the text table |
| `120`, `-40.5` | A number (a float token). Where a command takes an immediate (the `i` type in [field-api.md](field-api.md)), a whole number is written as the game's immediate token instead |
| `imm(5, 128)` | An immediate token: a whole part and a fraction byte (5 + 128/255) |
| `num(1)` | A float token where a whole number would become an immediate |
| `float_bits(0x44826000)` | A float token by its bits, for a value Lua would not print back exactly |
| `none`, `ground`, `unset`, `unset2` | The four single-word values the game reads alone (`FLT_MAX`, `FLT_MIN`, `0x7FFFFFFF`, `0x7FFFFFFE`) |

Operators: `==`, `~=`, `<`, `>`, `<=`, `>=`, `and`, `or`, `+`, `-`, `*`, `/`, `%`, `&`, `|`,
with Lua's precedence. `&`, `|` and `%` work on whole numbers, as the game converts to
integers for them. `not` exists only in `if not (E) then ... end`.

A few expressions on the disc have no shape in Lua, and the decompiler writes them with
helpers: `assign(a, b)` (an `=` used as a value), `op_add(a, b)` and the other `op_` names
(the compound operators used as values), and `rpn{words}`, the raw tokens of an expression
that leaves more than one value (rare: the USA disc has 115).

## Commands with lists

A command that takes a repeated group takes it as one table: a list of values when the
group is one value, otherwise one row per group.

```lua
queue_type9_tag1({obj.o3, obj.o4, party.vyse})
go.load_route_path(1800, {
  {-208, 94.5, -366, 0, 0, 0, 3},
  {-208, 95, -366, 0, 0, 0, 3},
})
```

The count the game reads is the table's length. Commands that send to every object take
`all` in place of the list (`create_objects_tag0f(5, all)`); they take their list as
plain arguments (`create_objects_tag0f(5, obj.o3, obj.o4)`).

## Moving the camera

A script can take the camera, move it and give it back with commands of the game's own. This
is how the Twin Dragon Pagoda's dock looks up at the storm over the roof:

```lua
camera_pose_from_live()                                   -- takes it over where it is now
camera_path_targets({{0, 26, 112, 0, 112, -170, 60}})     -- to a place (x, y, z), looking at another, in 60 frames
say(text.entry, 1)
camera_path_targets({{0, 22, 124, 0, 2.5, 26, 60}})       -- back to where the game's own camera stands
camera_effect_end(1)                                      -- and the game follows the player again
```

The script goes on when the camera is there, so no `wait` is needed for the way. More rows make
a curve through more places. Keep the player still meanwhile (`set(flags.f043F)`), and always give the
camera back.

## The port's commands

The disc's interpreter has 0x10A opcodes, read from the player's `main.dol`. The port adds
its own after them, for the mods; no disc script uses them, and a script that does runs
only in this port.

| Lua | Opcode | What it does |
| --- | --- | --- |
| `party_learn(member, id)` | 0x10A | Teaches a member (`party.vyse` to `party.gilder`, or 0 to 5) the spell or S-move with that magic table id (0 to 63) outright, as a prize. An S-move shows in the menus only when its record is one: a mod's new S-moves (ids 62 and 63, [tables.md](tables.md)) need their record from the same mod. The log names what was learned, and a member or id out of range is reported and changes nothing |
| `object_shown(key, on)` | 0x10B | Shows (1) or hides (0) at once the map object with that key ([map-objects.md](map-objects.md)). Only the drawing changes: its floor and the place to touch stay. 2 shows it from every floor, for as long as its file is loaded: for a person or a thing a mod brings into a disc room ([rooms.md](rooms.md), "People in a disc town"), which that room's floors do not list. `collision_select_entry(key, -1)` takes the floor of an object away and `collision_select_entry(key, 0)` puts it back. A key no object has is reported and changes nothing |
| `player_push(dx, dz, x0, z0, x1, z1, frames)` | 0x10C | A wind, a current or a moving belt: for `frames` frames it moves the player by `dx` east and `dz` south a frame, while they stand between `x0, z0` and `x1, z1`. It runs beside the script, which goes on at once, and does nothing while the player cannot move (flag 0x43F: a talk, a door). The player can walk against it, and runs about 1.7 a frame. Where the floor ends it moves them along the edge, never off it. For a rhythm start it with `later`, which counts exact frames; a `wait` in `loop()` would hold up the things the player touches, and the rounds of `loop()` take longer the more commands it has |

```lua
if flag(flags.f0C17) then
  party_learn(party.vyse, 62)
end
```

A room's objects are all there before its script's `init()` runs, and they start out shown.
So a room that remembers says in `init()` what is hidden:

```lua
function init()
  if flag(flags.f0D31) == 0 then
    object_shown(5011, 0)     -- the lantern's flame, until it is lit
  end
  return
end
```

## Text tables

```lua
-- text/me900a.lua: the text of field/me900a.sct, by message.
return {
  M03026_1 = { [[Hmm.\e]], speaker = "Gordo" },
  M03026_2 = { [[Hi.\nThere.\e]], speaker = "Old Man" },
  inline_1 = { "q18 ...", inline = true },
}
```

- The key is the message's name in the script (`text.M03026_1`); a message whose name is
  not a Lua name keeps it in `name = "..."`.
- `speaker` is the name from the line's `\h(《...》)` header, taken out so a translation or
  a name tag can use it; the compiler puts it back.
- The line keeps the box's codes as the game reads them (`\n` a new line, `\e` the end, the
  others in [docs/field-scripts.md](../field-scripts.md)). Text that is not plain ASCII is
  written with byte escapes, as Shift-JIS.
- `frame = {...}` appears only on a message whose condition frame is not the default.
- `inline = true` marks text a command takes in place (`print_text`), not a message.

Edited text changes only the text table: the compiler lays every message out again, so a
longer line needs no other change.

## Field scripts in a mod

A mod can bring its own field scripts (a fork addition): `mods/<mod>/events/<script>.lua`
with its text table in `mods/<mod>/text/<script>.lua`, in the same form as the converted
ones. When the game loads `field/<script>.sct`, it compiles the mod's Lua in place of the
disc's script. If two mods bring the same script, the later one in `load_order.txt` wins.

This works without `--scripts`. Then only the mods' scripts are compiled and every other
script loads from the disc, so a mod can ship a script it wrote itself without the player
converting their disc. With `--scripts`, a script that no mod brings comes from the
converted scripts, as above.

`files.<name>` holds the converted disc's names (`names/files.lua`, when the player has
run `--extract-scripts`) and each mod's own `mods/<mod>/names/files.lua`, in the same form
(`me999a_sct = "me999a.sct"`), for files the disc lacks, such as a room the mod adds. A
disc name keeps its value. A mod that uses a disc file's name should list it in its own
`names/files.lua` too, so the script compiles for a player who never converted the disc.

The log names each script a mod supplies:

    field script /field/me360b.sct from mod sky_sanctum: events/me360b.lua (552 bytes)

A mod's script must be its own writing, never a converted disc script, which is your
disc's data. The usual use is a script for a room the mod adds (a `.from` copy,
[files.md](files.md) "Copies of disc files"), as the bundled `sky_sanctum` mod does. A
save made in such a room loads on the world map once the mod is off (saves.md, "A save
in a mod's room").

A room of the mod's own (a script the disc does not have, such as `me360a`) stands on the
file the mod brings for it, and that file, a copy of another room's script, would play in
the Lua's place if the Lua could not. So at start-up the game compiles each such script
once. If one does not compile, or the mods' field scripts cannot play at all (a European
language, which plays the European disc's own scripts), the mod's field part is left out
for the run: its scripts and additions do not play, and the files that stand for its
scripts (`files/field/<script>.sct`, or its `.from`, beside an `events/<script>.lua`) are
not put on the disc. Its rooms then do not exist, so nothing leads into them, and a save
made in one loads on the world map. The log says why:

    skies::scripts: mod sky_sanctum: events/me360a.lua does not compile, so the mod's field scripts and rooms are left out: ...
    skies::files: mod sky_sanctum: field/me360a.sct.from left off: the mod's field scripts do not play this run

A script for a room the disc has that does not compile is only reported, and the disc's
script (or the file the mod brings for it) plays, as above.

A room entered from black needs a fade-in, or it stays black:

```lua
local text = require "text/me999a"

function init()
  set(flags.f043F)        -- hold the player while the room starts
  clear(flags.f0C01)
  return
end

function loop()
  if flag(flags.f0C01) == 0 then
    fn_8020170C(30)       -- fade in from black
    set(flags.f0C01)
    say(text.hello, none)
    clear(flags.f043F)    -- hand the player back
  end
  return
end
```

Pick flags no disc script uses for a mod's own state. The USA disc's scripts use none from
0xC00 to 0xDFF.

### Adding to a disc script

To add to a script without replacing it (a fork addition), a mod writes the new functions
in `mods/<mod>/events/add/<name>.lua`, with their text in `mods/<mod>/text/add/<name>.lua`.
`<name>` is a script's name or its start: `events/add/me099.lua` adds to every script whose
name starts with `me099` (the world map's `me099a` to `me099q`). When such a script loads,
the game converts the bytes about to play back to Lua, appends the mod's functions and
messages, and compiles the result. This also works without `--scripts` and without a
converted disc, and every mod's additions apply, in load order.

```lua
-- events/add/me099.lua (made up): an entry for an object with key 4099
function M04099()
  set(flags.f043F)
  say(text.island_sighted, 1)
  fade_to_black(30)
  wait(30)
  clear(flags.f043F)
  warp_request_stage(files.me999a_sct)
  return
end
```

- A function or message key the script already has is an error, and the script then plays
  as it is. Keep a mod's names its own (a prefix helps).
- To change what an existing entry does, write it as `function around.NAME()`. In a script
  that has `NAME`, the script's own is renamed `NAME_disc` (without the `available(...)`
  frame it started with) and the mod's takes its place, so the mod's can still call
  `NAME_disc()`. A script without `NAME` gets nothing of it. The function runs to the first
  line that is `end` alone. Calls and jumps to `NAME` elsewhere in the script reach the
  mod's, and so does code that ran on into the script's own: its `fall_into(NAME)` becomes
  `NAME()` and `return` (in the world map's `me099i` to `me099q`, the entry `M04034` runs
  on into Yafutoma's landing, `M04035`). A call rather than `jump(NAME)`, because the
  wrapper is placed at the end of the file and the game swaps a jump of more than 64 KiB. When several additions wrap the same `NAME` (two mods, in load
  order), each wraps the one before it: the later one's `NAME_disc()` calls the earlier
  wrapper (renamed `NAME_disc_2`, `_3`, ...), and the earliest calls the script's own. The bundled `sky_sanctum` mod wraps Sailors' Island's landing
  (`events/add/me099.lua`) to ask whether to fly on to the Sky Sanctum:

  ```lua
  function around.M04002()
    available(flag(flags.f043F) == 0)
    set(flags.f043F)
    ask(2, text.sanctum_landing, 1)
    switch(var.answer, 0, sailors, 1, sanctum)
    ::sailors::
    clear(flags.f043F)
    M04002_disc()           -- the island's own landing
    goto done
    ::sanctum::
    -- ... fade out, then warp_request_stage(files.me360a_sct)
    ::done::
    return
  end
  ```

- An island of the mod's own on the world map ([islands.md](islands.md)) has its landing's
  entry here too.
- The additions see the script's own messages (`text.<key>`) and `files.<name>` names, and
  the mod's `names/files.lua`.
- The log says which scripts got additions, and why one could not:

      2 additions to the disc's field scripts from the mods
      /field/me099a.sct: 1 addition from the mods

## What the compiler refuses

The compiler stops at the first error, with `<script>:<line>`: an unknown command or name,
a wrong number of arguments, a function that runs off its end, a function name longer than
16 characters (the script's table of entries holds 16), a `goto` to a label that does not
exist, a label or a function named like a command, `files.x` or `text.x` that the
tables do not hold, `none` inside an expression, and a jump the game would mangle (an
offset the interpreter byte-swaps). Every name is a constant, never a quoted string: the
text tables are the one place strings belong.

## Checking a change without the game

`tests/scripting/field_disc_check.c` (the `field_disc_check` target of the `units-only`
preset) runs the same round trip over `.sct` files outside the game, with the opcode table
`python3 tools/scripting/fieldscript.py table --disc <extracted disc>` writes. Its `-o`
writes the Lua too. Like everything converted from a disc, its output stays under `build/`.
