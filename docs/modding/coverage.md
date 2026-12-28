# What a mod can reach, and how it is checked

Every kind of thing a mod can change must reach everything the game reads of that kind:
a mod that edits the last record, row or entry must change the game, and an unmodded run
must give back the disc's bytes. On 2026-12-13 one list did not. epevent's event battles
(`patch.event_battles`) carried 72 rows of the 256 the field scripts ask for; every round
trip passed, because a round trip only compares the bytes a list carries, and Hard Mode's
edits of rows 72 to 246 never reached the game (fixed in 47ffb23). The checks below are there
so a short count cannot hide again.

## The rule

A list's range comes from the file, not from a number written down: it runs from its
table to the next thing in its block (the first enemy record, the end of the body, the end
of the symbol). Where the game's data has a fixed size (an executable table), the schema
says it, and a check proves the tables fill it.

## Each kind

| What a mod changes | Its range | Proved by |
| --- | --- | --- |
| Data tables (`tables/`, `--tables`): the executable's 21 tables and `battle/first.lmt`'s 4 | `count` records each, in `config/game_tables.json` | `tables.py check`: the tables at one symbol cover the whole symbol, and those of one file the whole file, with no bytes between or after them (the 4 zero bytes after the last enemy move are its declared `tail`). `tables_tests`: one mod file edits the last record of every table and only those bytes change; the key one past the last is refused. `--verify-tables` on the disc |
| Enemy stats and programs (`patch.enemy`, `enemy { ... }`) | every record the files' {id, offset} tables point at, all 0x20C bytes (0x8A of stats and the program) | `mod_coverage_check`: 736 records on the disc, every one found; `--verify-scripts` |
| Formations (`patch.formations`) | an .enp block's 10-byte entries from +0x2A0 to its first record | `scripting_tests`: a mod edits the last formation; `mod_coverage_check` on the disc |
| Encounter routes (`patch.encounter_rates`) | eight 0x84-byte routes, the whole .ect body | `scripting_tests`: a mod edits route 8; `mod_coverage_check`: every body on the disc is exactly eight routes |
| Event battles (`patch.event_battles`) | epevent's 0x25-byte rows from +0x640 to its first record (256 on the disc) | `scripting_tests`: a mod edits row 255, and 300 rows before the record give 300; `mod_coverage_check`: the rows reach the record, and (with `--scripts`) every `request_battle` row is one of them. Rows 256 to 319, the mods' own, are in no file (fork): `scripting_tests` writes the first and the last, refuses row 320, and finds the file's bytes unchanged |
| Ship-battle rules (`ships/`) | the whole `.tec` file (its length gives the rule count) | `--verify-scripts` converts each file back and compares every rule |
| Field scripts and their text (`events/`, `text/`) | the whole `.sct`, every instruction | the normal-form comparison of the whole script (`--verify-scripts`, `field_disc_check`) |
| Map objects (`--map-objects`) | the object section, from the header's count to the end of its lists | the section is written back byte for byte from the Lua and compared (`--verify-maps`); a section laid out any other way is refused |
| Battle effects (`effects/`) | the whole `.std` or `.sst` file | built back and compared whole (`effect_disc_check`, `--verify-scripts`) |
| Whole files (`files/`, `--files`) | the whole file | nothing to cut: the file is the mod's |
| The mods themselves (`mods/`) | every mod folder, up to 64 | `scripting_tests`: a 65th mod, or a folder name of 64 characters or more, is reported by name and skipped (before 2026-12-13 both were skipped without a word) |

The last five compare whole files or sections, so a part the Lua left out shows as a
difference; the first five are lists over the disc's own block (a byte no list carries
keeps the disc's), which is why they have their own checks.

## On the disc

    cmake --build --preset units-only --target mod_coverage_check
    build/units-only/mod_coverage_check <extracted disc>/files [--scripts <scripts folder>]

It walks every enemy file the game reads (epevent, `ecinit`/`ebinit`, every .enp and .ect,
the world map's archives of both), finds each list as the enemy scripts find it, and
accounts for every byte: the {id, offset} table, the list, the records, or unused space
(all 0xFF). Anything else, or a list that stops before the next thing in its block, fails.
It then checks what points into the lists: each route's formations against its map's, and
with `--scripts` each `request_battle` row against the event rows.

**2026-12-13**, the USA disc (in the Mac's Linux shell, gcc, the sources of this commit):
332 files, 478 blocks, 668,276 bytes; 736 records, 1,858 formations, 1,352 routes, 256
event rows; 32,160 bytes of unused space in 335 runs (the 0x60 bytes of 0xFF the .enp
files leave after each record); every byte accounted for. 3,408 route choices named a formation of their own map. The same check
built with the old 72-row count failed on epevent with "the list does not reach the first
record: 72 entries from 0x640 end at 0x10A8, but the first record is at 0x2B40". On the Mac
(macOS, a6d17d0) with `--scripts` over the converted field scripts: the same counts, and
1,274 `request_battle` calls, every one with a number for its row, ask for rows up to 246
of 256. The macOS release build of that commit then ran `--extract-tables` (all 25 tables
back byte for byte), `--extract-scripts` and `--verify-scripts` (736 records, 233
formation, rate and event tables, 63 ship rule files, 258 field scripts, 574 effect files:
none differs).

The world map's routes (4,057 choices, formations up to 31) are not matched to the
archive block a cell reads, so they are only counted.
