# Enemy scripts in Lua

The port can play the enemies' decisions, on foot and in ship battles, through Lua
scripts converted from the player's own disc ([decision 0023](decisions/0023-scripting-language.md); the survey of
the formats and the reasons are in the development notes).
The questions, pickers and actions a script can use are listed in
[modding/enemy-api.md](modding/enemy-api.md) (on foot) and
[modding/ship-api.md](modding/ship-api.md) (ship battles), generated from
`config/script_api.json`.

Built so far (steps 0 to 5 of the design): the runtime, the converters for the on-foot
programs and the ship-battle rules, their checks, extraction, the two hooks with their
shadow checks, each enemy's stats and drops, the formations, encounter rates and event
battles, and the mods folder with its load order and patches
([modding/enemy-scripts.md](modding/enemy-scripts.md), with an example mod).

**Results on the disc** (the Mac, 2026-11-18, macOS release build of 3122553):
`--extract-scripts` read 297 files with 736 enemy records holding 183 different programs,
and converted all 183; each passed the path check, none was left to the disc, and no
check was unfinished. `--verify-scripts` then matched all 736 records. The `opening`
replay (four on-foot battles, 15 enemy decisions) recorded with `--scripts
--check-scripts` and with `--scripts` alone both compared PASS against the plain
recording, frame for frame.

**Ship battles on the disc** (the Mac, 2026-11-18, b27ecda): all 63 rule files (48
different rule lists) converted and converted back to the disc's bytes; `--verify-scripts`
agreed. Of their 1,504 rounds, 408 are bare plays, 745 one-question functions and 351
`rule(...)`, almost all "always" rules whose unused fail play is not the pass play; every
magic play is named (`spells.x`). Session 35's ship battle, Vigoro's Draco (session 37,
to its sinking) and Bluheim recorded with `--scripts --check-scripts` and with `--scripts`
alone matched the plain runs: no difference in any enemy ship play, and random-number
traces byte for byte the same.

## Using it

**By default** (design step 6, 2026-11-18), with no flag, enemies on foot and enemy ships
play through the scripts in the port's own folder: SDL's preferences folder plus
`scripts` (`~/Library/Application Support/Skies Eternal/scripts` on the Mac,
`%APPDATA%\Skies Eternal\scripts` on Windows, `~/.local/share/Skies Eternal/scripts` on
Linux). The first run converts them from the disc into `scripts/retail` (about six
seconds on the Mac, checked as `--extract-scripts` checks them), and a run after an
update whose converter version changed converts them again. Mods go in `scripts/mods`
([modding/enemy-scripts.md](modding/enemy-scripts.md)). If the conversion fails, the log
says why and the disc's programs play. `--no-scripts` plays the disc's programs without
looking; `--scripts <dir>` uses another folder and also turns on the field scripts, which
stay behind the flag until they have passed their own soaks. The conversion goes through
a folder of its own and a rename, so two copies of the game starting at once (the replay
suite) never read a half-written one.

Before turning this on, every recorded play session was run under `--check-scripts` on
the Mac (5454d918): the whole of sessions 21 to 37 (s32 and s33 are empty) replayed, 15
runs and about 1.24 million frames, and 16 soaks of 20,000 frames with random battles,
the party kept alive so that enemies act (`--guard`), four of them sailing. No decision,
ship play, stats or table differed from the disc's.

    # Convert the enemy programs on your disc (once; again after a converter change)
    skies-eternal --disc <disc> --extract-scripts ~/skies-scripts

    # Check scripts already there against the disc, without writing anything
    skies-eternal --disc <disc> --verify-scripts ~/skies-scripts

    # Play with on-foot enemies deciding through the scripts
    skies-eternal --disc <disc> --scripts ~/skies-scripts --save-anywhere

    # The same, with the disc's own program run beside each decision and compared
    skies-eternal ... --scripts ~/skies-scripts --check-scripts

`--extract-scripts` and `--verify-scripts` read the disc, write or check, print a summary
and exit: 0 when every program converted and passed, 1 otherwise. They do not start the
game.

## What extraction writes

Everything under `<dir>/retail/`. It is retail data: never commit it, and don't share it.

| File | What |
| --- | --- |
| `names/moves.lua`, `names/spells.lua` | The constant tables, from the executable's action records (`lbl_802AD440`; the first 36 are the spells). A name is the record's text in lower case, spaces and `-_/.` as `_`, other punctuation dropped; a name more than one record carries gets the record's number (`moves.call_allies_29`) |
| `names/items.lua` | The items, for the drop rows: the same names `--extract-tables` writes ([game-tables.md](game-tables.md)) |
| `battle/ecinit<N>.lua`, `battle/ebinit<N>.lua`, `battle/epevent.lua`, `field/<map>.lua` | One file per disc file that holds enemy records, at the disc file's path with `.lua` |
| `field/<map>_rates.lua` | One file per encounter-rate file (`field/<map>.ect`): its eight routes |
| `ships/r<NNN><x>.lua` | One file per ship-battle rule file (`field/r530a.tec` becomes `ships/r530a.lua`) |
| `events/<script>.lua`, `text/<script>.lua`, `names/files.lua` | The field scripts (cutscenes and conversations) and their text, written and checked in the same pass ([modding/field-scripts.md](modding/field-scripts.md)) |
| `extraction.txt` | The converter version and the counts |

Each enemy in a file is one `enemy { ... }` call:

```lua
-- (made up)
enemy {
  source = { id = 12, program = 0x6C1F0E5A93B2D407 },

  ai = function(self, battle, party, enemies)
    if battle.round_is(1) then return move(moves.rock_toss, target.random_party()) end
    if self.hp_at_most(1/4) then return guard() end
    return attack(target.party_least_hp())
  end,
}
```

`source.program` is the **fingerprint** of the record's program: FNV-1a 64 over its 193
halfwords (64 steps of kind, index and next, and the end marker) as big-endian bytes
(`skies_enemy_program_fingerprint`, `src/formats/enemy_program.c`). The game finds a
record's script by it, because records move: a field's `.enp` block is copied to
`lbl_803036E8` when the field lets it go, and the copy has the same program at another
address. Records with the same program share one script; the first retail file that defines a
fingerprint wins, and a later file's copy of it is skipped. A mod's definition replaces it
([modding/enemy-scripts.md](modding/enemy-scripts.md)). `source.id` is the record's
number in its file, for people.

A program the converter will not convert (a test or picker number outside the tables, a
jump out of the program, or a loop of always-true steps) is written as a comment,
`-- keeps its disc program: <reason>`, and the disc's program plays for it.

### Stats and drops

The same call carries the enemy's stats: the first 0x8A bytes of its record, every byte
named by the `enemy` layout of `config/game_tables.json` (listed in
[modding/tables.md](modding/tables.md#enemy)).

```lua
-- (made up)
enemy {
  source = { id = 12, program = 0x6C1F0E5A93B2D407, record = 0x91D2A6E04C7B3F18 },
  stats = {
    name = "Testbat",
    width = 1,
    height = 1,
    element = element.red,
    flags = 0,
    rank = 3,
    exp = 291,
    gold = 69,
    hp = 1234,
    scale = 1.5,
    elements = { 10, 10, 12, 10, 8, 10 },
    statuses = {
      100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
      100, 100, 100, 100, 100, 0,
    },
    effect_status = -1,
    effect_resistance = 0,
    effect_threshold = 0,
    stats = { 20, 21, 22, 23, 24 },
    derived = { 25, 26, 27, 28, 29, 0 },
    drops = {
      { chance = 50, count = 1, item = items.moonberry },
      { chance = 255, count = -1, item = -1 },
      { chance = 255, count = -1, item = -1 },
      { chance = 255, count = -1, item = -1 },
    },
  },
  ai = function(self, battle, party, enemies)
    return attack(target.party_least_hp())
  end,
}
```

`source.record` is the fingerprint of the whole 0x20C-byte record as the disc holds it
(`skies_enemy_record_fingerprint`), because records that share a program can differ in
their stats. With `--scripts`, the game writes the stats over each record as it loads it,
before putting it into host order (`config_to_host`, `src/formats/battle_data.c`), so
nothing that reads the record changes. A field the table leaves out keeps the disc's
value, so `stats = { hp = 2468 }` changes the HP alone; `name` ends at a NUL and the rest
is filled with 0xFF as the disc's names are. `name` is the developers' Japanese label (written
with `\xNN` escapes); the US game shows enemy names from elsewhere, so editing it
changes nothing on screen. Unused bytes (`_pad_18`, `_pad_22`,
`_pad_5b`) are written only when they are not all 0xFF. An enemy may have stats and no
`ai` (a program the converter keeps on the disc), or `ai` and no stats.

A drop row is tried in order: the first whose `chance` (in 100; 255 or -1 for none)
comes up gives the battle results `count` of `item`. The items are named from the game
tables' names (`names/items.lua`, written by `--extract-scripts` from the executable's
item tables as `--extract-tables` names them). Measured on the disc: chances 0 to 100,
counts 1 to 30, every item a real item. `flags` and `rank` are named by what the game does
with them and not yet by what they mean; those names follow decision 0022 and change,
with an alias, when a trace explains them.

### Formations, encounter rates and event battles

The tables around the enemies are one call each, at the end of their file:

```lua
-- (made up) in field/<map>_ep.lua: which enemies of the file each random battle holds
formations {
  source = { block = 0xBB94DA63B9D1EFFD },
  formations = {
    [0] = { id = 1, group = 0, enemies = { 0, 0 } },
    [1] = { id = 2, group = 1, enemies = { 0, 255, 0 } },
  },
}

-- (made up) in field/<map>_rates.lua: how often encounters come, and which formations
encounter_rates {
  source = { block = 0xADC9B059A520A724 },
  routes = {
    [1] = {
      stage = 5,
      rate = 300,
      choices = {
        { formation = 0, weight = 60 },
        { formation = 1, weight = 40 },
      },
    },
    -- routes without encounters are left out
  },
}
```

(The converter writes one field a line; the made-up examples are folded.) `battle/epevent.lua`
ends with `event_battles { ... }`, the story battles' rows by battle number: each slot's
enemy and starting cell. The layouts are `formation`, `encounter_route` and `event_battle`
in [modding/tables.md](modding/tables.md). A formation's `enemies` are ids in its file's
enemy table (`source.id` of its `enemy { }` calls), and a route's `choices` name formations
by number. `source.block` is the fingerprint of the bytes the table sits in, from the
start of its block (an `.enp` up to its first enemy record, an `.ect` body, epevent's table
and rows), so the world map's blocks each have their own. Entries that are all 0xFF are
unused space: extraction leaves them out, and a mod may fill them
(`formations = { [4] = { ... } }`). So are routes without encounters as the disc writes
them (stage 0, rate 0, every choice's weight 0), and a route's trailing choices of weight 0
(the disc numbers them: choice n is formation n); a `choices` list a mod gives is filled
out the same way. Entries and fields a call leaves out keep the disc's.
With `--scripts` the game writes them over the block as it loads it, before the byte swap;
`--check-scripts` compares them with the disc's block instead.

### Ship battles

A ship-battle route's rule file holds one rule per round, four rounds to a turn: a test,
a value, and the play for when the test passes and when it fails (the format is in
the development notes). Each file becomes one `ship_ai`
call:

```lua
-- (made up)
ship_ai {
  source = { program = 0x3E9A0C5D11F27B48 },
  turns = {
    -- turn 1
    {
      cannon(1),
      function(self, party, battle) if roll_at_most(50) then return cannon(2, { lands_in = 2 }) end return focus() end,
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return guard() end,
      cannon(0),
    },
  },
}
```

A rule whose test is "always" is written as its play. A rule with a test the API names
is a function that asks it once. Anything else (the disc's one rule with test 30, which
no case of the game handles, or an "always" rule whose unused fields are not the
defaults) is written as `rule(test, value, pass, fail)`, which the game evaluates as the
disc's rule, so every file converts. `source.program` is the fingerprint of the file's
rules (FNV-1a 64 of its bytes, `skies_ship_rules_fingerprint`). The ship scripts run in a
Lua state of their own, because `guard()` and `magic()` mean other things on foot.

## How a decision runs

`battle_ai_assign_enemy_command` (fn_8008A424, `src/game/battle/board_ai.c`) is where the
game asks an enemy what to do. With `--scripts` it calls
`skies_enemy_script_decide` (`src/features/scripting/enemy_hook.c`) first:

1. The hook takes the fingerprint of the member's record program and looks for its
   script. Without one, the disc's program runs.
2. It calls the script's `ai(self, battle, party, enemies)`. Each question is a call of
   the retail test (`lbl_802DFB10[index](slot, member)`), so it reads the same state and
   draws from the same random-number generator in the same order as the step loop.
3. The script returns an action (`attack`, `guard`, `run`, `magic`, `move`), which is a
   command number and a picker. The function then applies the picker and maps the
   command exactly as it does for the disc's choice.

When a script fails (a Lua error, a result that is not an action, the instruction limit,
or `stuck()`, which is the disc's error loop), the hook puts back the random-number
state and the member's +0x10 word (which the `take_` questions clear), logs the failure
once, and leaves that program to the disc for the rest of the session.

`--check-scripts` runs the script in the loop's shadow: the hook saves the random state
and the +0x10 word, runs the Lua with every question logged, puts both back and lets the
step loop decide. At the loop's choice `skies_enemy_script_disc_chose` compares the
command, the picker (copies of one picker count as the same), the random state after,
and the +0x10 word after. A difference is FATAL, with the Lua's questions and answers in
the message; `tools/run/run.py` catches it. The game plays the disc's choice either
way, so a check run plays exactly as main. The first matching decision and every tenth
log an INFO line with the count.

### In a ship battle

`ship_enemy_fill_play_record` (fn_80143734, `src/game/shipbattle/ship_turns.c`) makes the
enemy ship's card for a round. With `--scripts` it calls `skies_ship_script_play`
(`src/features/scripting/ship_hook.c`) first, which takes the fingerprint of the loaded
rule file (`lbl_80347048`), finds its script and runs the entry for this turn and round.
A question is answered by the game's own rule test: the hook writes a rule with that test
and value into a rule list of its own, points `lbl_80347048` at it, and calls
`ship_ai_evaluate_rule`, so the answer reads the same state and draws the same random
number as the disc's rule. A turn or round the script leaves out, like a file without a
script, is played from the disc's rules. A failing script puts the random state back and
leaves its file to the disc's rules for the session. `--check-scripts` works as on foot:
the Lua runs in the shadow, the disc's rule plays, and `skies_ship_script_disc_chose`
compares the two plays and the random state, stopping the run at a difference.

## How the scripts are proven

Five layers, so that "the Lua plays as the disc does" is tested rather than assumed.

1. **Unit tests in `tools/checks.sh`** (no disc): `tests/scripting/scripting_tests.c`
   builds with the `units-only` preset and runs the sandbox, the error reports, the
   constant tables, the converter on made-up programs (straight, shared steps, loops,
   raw numbers, refusals), and the path checker, including deliberately wrong scripts
   it must catch. `tools/scripting/script_api.py check` keeps the API table, its header
   and its reference in step. `tests/scripting/pagoda_fights_tests.c` plays a bundled mod's
   whole fights against a stand-in battle, and fails on an action the copied enemy's
   program does not have (the game would stall on it).
2. **The path checker at extraction and `--verify-scripts`** (needs the disc):
   `src/features/scripting/program_check.c` runs a model of the step loop and the Lua
   side by side over every list of answers, depth first, and requires the same questions
   in the same order and the same action on every path. Copies of one test count as one
   question; test 30 (always) asks nothing. A loop has endless paths; the walk stops a
   path where the pair (disc step, Lua step function) was already reached by another
   path, which covers every path of every length because the converter's step functions
   keep no state. `--extract-scripts` checks each program as it writes it, then loads
   the folder as the game would and checks every record against the script the game
   would find. Before any of that it compares every entry of the two retail tables with
   `config/script_api.json`, so a wrong mapping stops the extraction.
3. **The round trip for ship rules, at extraction and `--verify-scripts`** (needs the
   disc): a ship script is converted back to rules (`skies_ship_rules_from_lua`): a play
   is an "always" rule, `rule(...)` is itself, and a function is run twice, answering its
   question yes and then no; it must ask exactly one question, the same both times, and
   return a play each time. The rules must equal the disc file's, value for value. The
   unit tests do the same on made-up rules that use every test and every default, and
   check that a hand-written round asking two questions, or another question on the
   other answer, is refused.
4. **The byte round trip for stats and tables, at extraction and `--verify-scripts`**
   (needs the disc): each record's stats are written over a copy of the record in which
   every byte they say is scrambled (`skies_tables_record_scramble`), and the copy must
   equal the disc's record; each formations, rates and event-battle call the same over a
   copy of its block. The unit tests do the same on made-up records and blocks, and check
   patches, a name too long, a misspelt field and element, and an entry past the end.
5. **`--check-scripts` during play**: the real step loop and the real rule beside the Lua,
   as above, and each loaded record's stats and each loaded block's tables written to a
   copy and compared with the disc's. Run it on a soak or a replay; a clean run means every decision of that
   run matched in command, target rule, random state and flags, every ship play in all
   four fields and the random state, and every enemy loaded had the disc's stats.

## The sandbox

`src/features/scripting/scripting.c`. Scripts get the base library without `load`,
`loadfile`, `dofile` and `collectgarbage`; `string` without `dump`; `table`; `math`
without `random` and `randomseed`; `utf8`. No io, os, debug, package or coroutine.
`require` loads only Lua source under the scripts folder. Precompiled chunks are refused.
Each file has its own environment (globals it sets stay in it). A call stops after ten
million instructions and the state is held to 64 MB. Errors carry the file and line.

The constant tables are strict: reading `moves.rock_tos` is an error that names the
closest constants, and every `moves.x` and `spells.x` in a file is checked when the file
loads, not when the line first runs.

## For developers

| Where | What |
| --- | --- |
| `extern/lua` | Lua 5.4.9, built by `cmake/SkiesScripting.cmake` as `skies_lua` |
| `src/features/scripting/scripting.{h,c}`, `script_files.cpp` | The state, the sandbox, loading, constants, errors |
| `src/features/scripting/enemy_api.{h,c}` | The Lua API (`self`, `battle`, `party`, `enemies`, `target`, the actions) and the fingerprint registry |
| `src/formats/enemy_program.{h,c}` | The fingerprint and the converter from a program to Lua |
| `src/features/scripting/program_check.{h,c}` | The path checker |
| `src/features/scripting/extract_scripts.c` | `--extract-scripts` and `--verify-scripts` (the disc walk, the names) |
| `src/features/scripting/enemy_hook.c` | `--scripts` and `--check-scripts` on foot, and the stats written as a record loads |
| `config/game_tables.json` (`enemy`, `formation`, `encounter_route`, `event_battle`), `src/features/tables/` | The layouts and the codec that reads and writes them (decision 0025) |
| `src/features/scripting/enemy_tables.{h,c}` | Where the formations, rates and event rows are in a block, their Lua and their round trip |
| `src/formats/ship_rules.{h,c}` | The ship rules' fingerprint and the converter to Lua |
| `src/features/scripting/ship_api.{h,c}` | The ship Lua API, its registry, and the conversion back to rules |
| `src/features/scripting/ship_hook.c` | `--scripts` and `--check-scripts` in ship battles |
| `config/script_api.json`, `tools/scripting/script_api.py` | The API table, generating `script_api_generated.h`, `docs/modding/enemy-api.md` and `docs/modding/ship-api.md` |
| `tests/scripting/` | The unit tests and their made-up scripts |
| `docs/modding/enemy-scripts.md`, `docs/modding/example-mod/` | Mods: the folder, load order, patches, and a made-up example the unit tests load |

To change the API, edit `config/script_api.json`, run
`python3 tools/scripting/script_api.py generate`, and commit the four files together. A
change to what the converter writes bumps `SKIES_ENEMY_CONVERTER_VERSION`
(`src/formats/enemy_program.h`), so players know to extract again.
