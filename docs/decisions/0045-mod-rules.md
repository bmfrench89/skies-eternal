# 0045: Mod rules for numbers in the game's code

Status: accepted (2026-12-13, for the bundled Encore mod, which Endymion then dropped as
unfinished upstream). No bundled mod sets a rule now; they are there for mod makers, and
`tools/mods/disc_mod.py` writes them for a disc mod that changes those numbers.

Disc mods change numbers the game keeps in its code as well as in its tables. Skies of
Arcadia Legends Encore, which the port was to ship as a bundled mod, multiplies Blue Rogues' and
Prophecy's power by 3 and 30 where the console has 10 and 100, sells at most 10 of an item
where the console has 99, and makes random battles twenty times rarer by changing one
constant. A Lua mod has no way to reach those: they are instructions, not data.

**Decision:** a mod may set named *rules*, each a number the game's code uses, in a
`rules.lua` (`rules { name = value }`), listed in
[docs/modding/rules.md](../modding/rules.md) and `src/features/scripting/mod_rules.c` with
the console's value, a range and where the game reads it. The game's code asks for the rule
where it had the constant (marked `skies: mod rules`), and gets the console's value unless a
loaded mod set it, so play without mods is the console's and replays are unchanged. Rules
load with the enemy scripts (`skies_scripts_load`), in the mods' load order, a later mod
winning; `--no-scripts` leaves every rule at the console's value.

**Why named rules, not patches to the executable:** a rule says what it changes, is checked
when the mod loads, and survives the code being renamed and restructured, where an address
or a byte pattern would not. Each new rule is a small, reviewed change to one function.

**Rules for behaviour:** where a mod changes what code does rather than a number, a rule
can be a switch, 0 the console's code and 1 the mod's, written as port code beside the
console's. None is needed yet: Maeson's mod stops random battles while B is held, which the
launcher already offers to every player (Hold B to avoid battles, `--hold-b-skips-battles`),
so the bundled copy leaves it to that option (Endymion, 2026-12-13).
