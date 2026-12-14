# Maeson

**Skies of Arcadia Legends Maeson** 1.51 (2023) by Maeson, a rebalance and difficulty hack
for the GameCube's *Skies of Arcadia Legends*. The original, for the US disc, is at
https://www.romhacking.net/hacks/2859/, with its own readme. This copy is not the original
release: the port converted it into Lua, and every change in it is Maeson's.

Maeson's readme thanks, and so do we:

- **cleartonic**, for the hack that stops random battles while B is held, which Maeson
  adapted with their permission (https://www.romhacking.net/hacks/5314/);
- **Tortigar and Taikocuya**, for ALX (https://github.com/Taikocuya/ALX);
- **ADnova**, for the SoAL Editor;
- the Skies of Arcadia Wiki and Esoarcadia, and Overworks and Sega.

Maeson's release gives no license; the port ships this conversion with Maeson's credit and
a link to the original.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods) and start a new game or load a save. Turn it off the same
way. It changes the game's tables as the game starts, so switch it on or off before
starting.

## What it changes

In Maeson's words, summarised:

- Magic is cheaper and quicker to learn, S-moves are rebalanced, and big groups of enemies
  give more magic experience early on.
- Character growth and the experience curves are adjusted.
- Healing items are toned down, fish get uses, and weapons, armor, accessories and Cupil
  are reworked; accessories have fewer character limits.
- Every enemy is tougher, bosses get minions and can be poisoned, and every enemy ship is
  harder.
- Unused ship equipment is restored, decorative gear is made useful, more spells work in
  ship battles (Sacrum among them), and ship battles and the extra bosses give better
  rewards.
- Hold B and no random battle starts. In the port this is the launcher's own option, for
  any game: Gameplay, **Hold B to avoid battles**. Turn it on with this mod to play as
  Maeson intended.

## How it was made

Maeson shipped the mod as a patch for the US disc. `tools/mods/disc_mod.py` compared the
patched disc's files with an unmodified one and wrote only what Maeson changes, by name:

- `enemies.lua`, `formations.lua`, `story_battles.lua`: the enemies, random battles and
  story battles (`patch.enemy`, `patch.formations`, `patch.event_battles`). Where Maeson
  changed one copy of an enemy the disc holds in several files, the patch says
  `{ here = true }` (that file's copy) or `{ block = n }` (one region of the world map).
- `ships/`: the ship battles' rules.
- `tables/`: items, equipment, magic, S-moves, characters, crew, shops, ships, the
  experience curves and the treasure chests, with the new item and magic descriptions,
  the ship magic menu's lines and two crew members' lines.

No game data is in this folder; every number here is one Maeson chose. Two of Maeson's
battle files (`ecinit004`, `ecinit083`) are one byte short of a whole enemy record; the port
keeps your disc's byte there.

## Using it to learn modding

Copy this folder under another name first (the game puts its own copy back when a new
version comes), then see
[docs/modding/enemy-scripts.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/modding/enemy-scripts.md)
for the patches,
[docs/game-tables.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/game-tables.md)
for `tables/`, and
[docs/modding/disc-mods.md](https://github.com/itsendymion/skies-eternal/blob/main/docs/modding/disc-mods.md)
for bringing over another disc mod the same way.
