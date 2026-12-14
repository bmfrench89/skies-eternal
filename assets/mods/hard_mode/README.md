# Hard Mode

**Skies of Arcadia Legends: Hard Mode** 1.0 by Marcel Renner (Taikocuya), a difficulty
hack that makes every fight harder, ship battles included. The original, for the
European GameCube disc, is at https://github.com/Taikocuya/SOALHM; its author has since
gone on to Skies of Arcadia Legends Encore (https://github.com/Taikocuya/SOALE). It is
shared under the zlib license (`LICENSE.txt`), and this copy is an altered version: the
port converted it, and it is not the original release.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods) and start a new game or load a save; it changes battles
from the next one on. Turn it off the same way.

## What it changes

- Enemies: more HP, stronger stats (vigor, will, quick, attack, defense, magic defense),
  different drops, and for some of them new battle tactics (`enemies.lua`).
- Ship battles: tougher enemy ships with stronger, longer-ranged, more accurate cannons
  (`tables/enemy_ships.lua`).
- Random battles on the field maps and the world map: other groups of enemies
  (`formations.lua`).
- Story and boss battles: other groups of enemies (`story_battles.lua`).

The author's own advice still holds: don't run from battles, open every chest, keep your
equipment current, and lean on Aika's and Enrique's shields and Fina's healing.

## How it was made

Hard Mode shipped as whole game files for the European disc. The port changes the game
with small Lua files instead, so `tools/mods/disc_mod.py` compared Hard Mode's files with
an unmodified disc and wrote only what Hard Mode changes, by name: an enemy's file and
number, a stat, an item, a move. Its new enemy tactics were turned into Lua by the port's
own enemy-program converter and checked against the original programs on every path. No
game data is in this folder; every number here is one Hard Mode chose.

Two things to know:

- Hard Mode's `battle/ebinit008.dat` is one byte short of a whole enemy record. The port
  keeps your disc's byte there.
- Where Hard Mode gave enemies that share one set of tactics different tactics, each gets
  its own (`own_ai`); where they all changed alike, the shared tactics change (`ai`).

## Using it to learn modding

Every file here is a mod you can read and change. Copy this folder under another name
first (the game puts its own copy back when a new version comes), then see
[docs/modding/enemy-scripts.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/modding/enemy-scripts.md)
for `patch.enemy`, `patch.formations` and `patch.event_battles`,
[docs/game-tables.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/game-tables.md)
for `tables/`, and
[docs/modding/disc-mods.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/modding/disc-mods.md)
for bringing over another disc mod the same way.
