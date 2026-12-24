# Field scripts (.sct)

Every cutscene, NPC conversation, chest, shop door, discovery and ship-battle turn in the
game is driven by a field script: `field/meNNNx.sct` on the disc, 258 files, one or more
per area. This page is the format as the port reads it, the read-only tool that turns a
player's own scripts into text, what a static check of all of them found, and how the
dialogue maps onto the characters on screen. They can be edited as Lua: the language is
in [modding/field-scripts.md](modding/field-scripts.md), the design in
the development notes.

Where the facts come from: the format from the port's decoder
(`src/formats/script_data.c`) and the interpreter's handlers (`src/game/field/script_*.c`),
read from the code; the counts from running `tools/scripting/fieldscript.py` over the
extracted US disc on the Mac (2026-11-18). Nothing here has been traced in a run unless it
says so. **Every script on this page is made up**; a script decoded from the disc is
retail data and never goes in git.

## The tool

`tools/scripting/fieldscript.py` reads the scripts from the folder the disc was extracted
to, the way the interpreter steps through them, and writes under `build/fieldscripts/`
(never commit what it writes):

```sh
python3 tools/scripting/fieldscript.py dump     --disc <extracted disc>   # one .txt per script
python3 tools/scripting/fieldscript.py check    --disc <extracted disc>   # the static check
python3 tools/scripting/fieldscript.py speakers --disc <extracted disc>   # who says each line
python3 tools/scripting/fieldscript.py table    --disc <extracted disc>   # the opcode table for field_disc_check
```

`--disc` is the folder holding `sys/main.dol` and `field/*.sct` (on the Mac,
`skiesrebuilt-direct/extracted`). `--only me013a` limits a run to some scripts. It needs
only Python 3.10.

The tool and the port cannot disagree about the layout, because they share their sources:

- **Which handler each opcode runs** comes from the player's `main.dol` (the descriptor
  table `lbl_802F7940`, 0x10A entries of `{flags, kind, handler}`), as the port fills it
  at startup (decision 0005). The handler's address gives its name through
  `config/names.json`, and the mnemonic is the handler's Lua name from
  `config/field_script_api.json` ([modding/field-api.md](modding/field-api.md)).
- **Each handler's operands** come from the `handler_layouts` table in
  `src/formats/script_data.c`, the layout strings the port's byte-order conversion walks
  every script with.

`dump` writes `<script>.txt`, `index.txt` (entries, instructions, messages, problems per
script) and `opcodes.txt` (each opcode's handler, layout, descriptor flags and how often
the disc uses it). A made-up excerpt of a dump:

```
init:
  00000  frame 1
  00010  if not (flag[0x509] == 0) -> L0002C
  0001C  set flag[0x43F]
  0002C  call -> soundsetup
  00034  return

M03026:
  01200  frame flag[0x400] == 1
  01210  face 3026, 2
  01224  say Ms001 "\h(《Gordo》)Hmm.\e", none
  01230  +later 70, { face 30000, 1 }
  01264  say Ms002 "\h(《Vyse》)Hi.\e", 1
  01274  return
```

Offsets count from the start of the body. A label is an entry's name, or `L` and the
offset of a jump target. `+` marks a command the script does not wait for (below).

## The file

The disc stores each script AKLZ-compressed (`aklz_decode_slice`); unpacked, it is
big-endian:

| Offset | What |
| --- | --- |
| +0x0 | `u16[4]` the date the script was compiled (2002, month, day, a number); never read |
| +0x8 | `u32` entry count |
| +0xC | the entries, 0x14 bytes each: `u32` offset from the body (low two bits are flags, which no script on the disc uses) and `char[16]` the name |
| +0xC + 0x14 × count | the body: code, message frames and strings, to the end of the file |

`field_script_load` copies the entry table and the body into the field engine's state
(`lbl_8030CEA0`) and appends a return word.

### Entries

An entry is a named place in the body that something outside the script can start. The
names follow conventions:

| Name | What starts it |
| --- | --- |
| `init` | `field_script_runtime_reset`, once, when the area loads; it runs to its end in one go |
| `loop` | the runtime, whenever the main cursor is idle at a return with nothing on the call stack |
| `M03000` to `M04999`, `M06000` to `M06999` | the player touching (talking to, examining) the scene object with that id: `field_ship_nearest_target` runs entry `M%05d` of the object's id through `script_entry_select_number`, if `script_entry_test_number` says it is available |
| `Ms…`, `M…` message names, `MA…` | message frames (below); most are shown by a command in the same script, and 6,951 by none (event cuts' lines, presumably shown by name from the event data; not traced) |
| cut, event and helper names (`eve_a09`, `A15cut2`, `savein`, …) | other entries and the scripts' own `call`s |

On the disc: 56,118 entries over the 258 scripts.

### Instructions

Code is a sequence of 32-bit words. An instruction is an opcode word, then its operands,
which the opcode's handler steps over when the interpreter parses it (message 1):

| Layout letter | Operand |
| --- | --- |
| `X` | an expression (below) |
| `W` | a raw word |
| `J` | a jump: the word's own address plus the word with its low two bits cleared |
| `S`, `T` | a string (a file name, a sound name, message text): its offset from the word's address |
| `R` | a message frame: its offset, masked like `J` |
| `N( … )` | a count, then the group that many times |
| `C … P( … )` | a count kept for a later group |
| `@` | the operands start at the opcode word itself |
| `!` | the handler never moves the cursor on |
| `#9`, `#A`, `#B` | opcode 9's frame; a broadcast (`create_objects_*`: an expression, a count, then that many expressions, or 0x10000 for "all"); a payload (`register_payload`: a delay, a byte count and one instruction run that many ticks later) |

A word 0xD before an opcode word is the **chain marker** (`+` in the dump). Of the
469,517 instructions on the disc, 87,634 carry it.

### How the interpreter runs them

The field runs one main cursor (`field_script_runtime_tick`, every frame):

- When no blocking command is still running, it parses the next command
  (`script_command_parse`). A handler that finishes at once returns 0; one that has to
  wait (a message on screen, an object walking, a fade) returns 1 and becomes a task
  that gets message 2 every frame until it answers 0.
- A command is **blocking** unless it carries the chain marker or its descriptor's flags
  say otherwise. After a chained command the next command is parsed on the same tick,
  so `+` starts several things at once (a camera move, a walk and a line). After an
  unchained one the cursor waits.
- `call` pushes the return address (32 deep) and jumps; `return` pops it, or with
  nothing pushed ends the script, and the runtime goes back to `loop`.
- `register_payload` puts one instruction in the lazy buffer (384 slots) to be parsed
  after its delay, which is how a face changes partway through a line.

### Control flow

| Opcode | Mnemonic | What it does |
| --- | --- | --- |
| 0 | `if` | evaluates the expression; when it is 0, jumps (the dump writes `if not (…) -> L`) |
| 3 | `switch` | evaluates the key, then `{tag, jump}` pairs; tag 0xFFFFFFFF is the default |
| 0xA | `goto` | jumps |
| 0xB | `call` | pushes and jumps |
| 0xC | `return` | pops, or ends the script |
| 0xF | `end_tick` | ends this tick's chain: a one-tick yield |
| 9 | `skip_to_marker` | a frame (below) |

### Expressions

Every operand marked `X` is a small stack machine over 32-bit tokens, ended by 0x1D
(`script_eval_expression`). The compiler kept the source's arithmetic, so the dump shows
things like `270 - 180`.

| Token | Pushes or does |
| --- | --- |
| 0 to 22 | an operator on the top two values: `<` `<=` `>` `>=` `==` `!=` (0 to 5), `&` `|` (6, 7 and 16, 17), `&&` `||` (8, 9), `=` (10: the bottom value takes the top's, and both stay), `*` `/` `%` `+` `-` (11 to 15 and 18 to 22) |
| 0x50xxxxxx | a numbered variable (`var[n]`): 0 the party's gold (`gold`), 1 the value Vyse's title is worked out from (`title_points`), 2 to 7 each character's HP (`hp_vyse` to `hp_gilder`), 0x4A a level byte; the rest are the script variables at `lbl_8030CEA0+0x1544`, of which 9 holds the answer to the last choice (`answer`) |
| 0x40xxxxxx | an entry of the second variable table (`table[n]`, +0x1674) |
| 0x20xxxxxx | a game flag (`flag[0x…]`, the bit array at `lbl_80310B3C`) |
| 0x10xxxxxx | a byte of `lbl_80310A1C` (`byte[n]`) |
| 0x08xxxxxx | an immediate: a signed 16-bit whole part and a fraction byte over 255 |
| 0x04xxxxxx | a float, in the next word (how the compiler writes almost every constant) |
| FLT_MAX, FLT_MIN, 0x7FFFFFFF, 0x7FFFFFFE alone | "no value" (`none` in the dump); FLT_MIN under a position means "snap to the ground" |
| nothing before the 0x1D | the result of the operand before it in the command, skipping "no value" ones (the dump shows 0): the evaluator returns a stack slot it did not write. 31 operands on the US disc, the loop flag of Antonio's first walk among them |

The result is the value at the **bottom** of the stack. Setting a variable is an
expression too: `set_battle_setting` reads the variable's token as the expression's first
word, so `var[55] = var[14]` stores and returns the value.

### Frames and messages

Opcode 9 is followed by words up to a 0x1D word, which its handler skips. It has two
uses:

- **At the start of an entry**, the frame is the entry's condition:
  `script_entry_test_number` evaluates it and lets the player start the entry only when it
  is not 0. Most are `frame 1`; some are a flag test.
- **A message**: a frame followed by the message's text (a C string, padded to a word)
  instead of another instruction. The message commands (`print_mes`, opcode 0x90;
  `message_payload` for a choice; `message_panel_slide`) point at the frame, check its
  first word is 9 and show the text after it. A message reached by flowing into it ends
  the flow.

When `print_mes` or `message_payload` has a value, the game writes `\c` over the text's
last two bytes (every such text ends in a code, so this turns a page end into a close).

The text is ASCII with the dialog box's backslash codes (`message_window_parse_message`;
the letters are the table `lbl_802E4C70`, read from the DOL):

| Code | What the box does |
| --- | --- |
| `\n` | new line |
| `\h(name)` | the speaker's name, in 《 》 (Shift-JIS brackets); an unnamed box has a full-width space; a space inside a name is byte 0x7F |
| `\e` | end of the page: wait for the button |
| `\c` | end of the message: close |
| `\a(n)` | pause n frames (20 by default) |
| `\b` | another text scale |
| `\d`, `\u` | box shapes |
| `\p(r,g,b)`, `\r` | a colour; back to the default |
| `\s(n)` | a per-character value of the box's (`size_3C`; its meaning is not worked out) |
| `\x` | the player cannot skip this line |
| `\wc(n)`, `\wo(n)` | fade-out and fade-in time |

On the disc's messages only `\n`, `\h`, `\e` and `\c` appear.

### Quirks the game keeps

- 19 opcode words (15 `goto`s and 4 `return`s) are stored little-endian; `script_command_parse` swaps an
  opcode word above 0x10000 in place when it reaches it.
- `goto` swaps a jump offset between 0x10000 and 0xFFFF0000 the same way, which also
  mangles a backward jump of more than 64 KiB: the two on the disc (ME017H, ME017I) point
  outside their files. They are the check's only problems (below).
- Three camera commands (`@` layouts) read their opcode word as the expression's first
  token, which pushes nothing.

## The static check

`check` decodes every entry's flow and reports, per script, what the game would trip
over: a flow that does not decode, a jump outside the body, an instruction that overlaps
another or a string, a string without its end, a message offset that is not a frame,
and a flow that reaches a handler that never moves the cursor (the script would stall).
It exits 1 if any script has one. It also counts what is odd but harmless: code no flow
reaches, expressions that leave more than one value, little-endian words, message codes
the box does not know, and opcodes no script uses.

On the US disc (2026-11-18):

- **Two problems, both known**: the mangled backward `goto`s in ME017H and ME017I
  (`src/formats/script_data.c` logs them at load). Everything else decodes: no unknown
  opcode, no overlap, no stall, every flow ends at a return, a jump or a message.
- 258 scripts, 56,118 entries, 469,517 instructions, 25,347 messages; 219 of the 266
  opcodes are used, and 30 handlers with real operands are never used.
- 18,874 words no flow reaches, in 230 scripts: dead code after returns, and a few old
  fragments.
- 83 expressions leave two values (the first is used), such as an object id followed by
  a stray number: a slip in the source that the game never notices.

### Leftovers

Read from the scripts, not seen in a run:

- **Developer menus.** Five scripts keep the Japanese text of a bounty-fight test menu
  (`wanted_test`: pick an opponent and a level range, from the first Piastol fight to
  Vigoro and Daikokuya). Pirate Isle's script (ME004A) keeps its code too, in an entry
  (`wanted_check`) that nothing in the scripts calls. The Delphinus scripts call
  Japanese warp menus (cities, dungeons, other) and a Japanese version of the helm
  choice; whether anything reaches those calls on a retail save is unknown.
- **Japanese text**: 973 lines in 19 scripts, almost all in those menus.
- **Placeholders for cut content**: 24 lines, in Japanese and signed by Pinta, that say
  that if they ever show on the GameCube, the script has a bug, because the message was
  cut.

## Who says what

`speakers` lists every line with its speaker and finds which scene object speaks it, from
the scripts alone. It writes `speakers.tsv` (each line: script, entry, label, speaker,
the objects whose face was set since the line before, and the text) and `objects.tsv`
(each named scene object: script, object id, speaker, and the evidence).

Two kinds of evidence:

- **Faces.** Scenes set the speaker's face as a line starts:
  `post_object_tag03 <object>, <expression>` posts actor command 3
  (`script_cmd_copy_model_vector`, [lip-sync.md](lip-sync.md)). The objects faced since
  the previous line vote for the line's speaker.
- **Talk entries.** Entry `M03026` is object 3026's talk script, so the non-party
  speaker of its lines is that object.

On the disc: 26,606 lines (choices are listed but not counted as speech), 26,043 with a
named speaker, 333 speakers. 3,862 lines have a face set before them, and the votes
give the party one object each, the same in every scene: **Vyse 30000, Aika 30001,
Fina 30002, Drachma 30003, Enrique 30004, Gilder 30005**. 1,261 other scene objects get
a name, 1,096 of them from their talk scripts.

What it does not give yet: which model, and so which face textures, an object id loads.
That is in each area's map data (the object lists in the `.mld` files), the next format
to open. Joined with it, the port could find a line's speaker on screen directly, where
lip sync now learns faces from runs ([lip-sync.md](lip-sync.md), `speakers.py`). The
event cuts' lines (6,951 shown by name from outside their script) set their faces from
the event data, so the scripts alone name their speakers but not their objects.
