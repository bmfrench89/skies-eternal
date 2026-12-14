# Mod rules

Some of the game's numbers are written in its code rather than kept in a table: how hard
Prophecy hits, how many of an item a shop sells you, how often random battles come. A mod
changes them with a `rules.lua` in its folder (`mods/<mod>/rules.lua`, beside its enemy
scripts):

```lua
rules {
  prophecy_power = 30,
  shop_hold_limit = 10,
}
```

A rule no mod sets keeps the console's value, so the game without mods plays (and replays)
as the console does. The mods' `rules.lua` files run in load order, and a later mod's value
wins. A file that names an unknown rule, gives a value that is not a number or one outside
the rule's range is reported in the log and changes nothing. The log lists every rule the
mods changed as the game starts.

| Rule | Console | Range | What it changes |
| --- | --- | --- | --- |
| `blue_rogues_power` | 10 | 0 to 1000, whole | Blue Rogues' power for each crew member aboard, times the party's spirit limit (`battle_action_resolve_power`, `battle_action_damage`) |
| `prophecy_power` | 100 | 0 to 1000, whole | Prophecy's power, times the party's spirit limit (`battle_action_damage`) |
| `shop_hold_limit` | 99 | 1 to 99, whole | The most of an item a shop sells you up to: the Buy list greys an item you hold this many of (or more), and the count you buy stops there (`shop_build_buy_list`, `shop_buy_count_step`). Chests and battles still give up to 99 |
| `encounter_scale` | 0.5 | 0 to 4 | The factor on the chance that a step starts a random battle (`encounter_scheduler_step`): 0.05 makes random battles about ten times rarer, and the encounter rate setting multiplies it in turn |

The rules are read where the game uses each number; in the port's source a
`skies: mod rules` comment marks each place, and `src/features/scripting/mod_rules.c` lists
them. A rule for another number of the game's code is added there, with the console's value
as its default.
