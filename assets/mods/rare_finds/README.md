# Rare Finds

**Rare Finds** by bmfrench89: four new weapons for *Skies of Arcadia Legends*, one each for
Aika, Drachma, Gilder and Enrique, that no shop sells. Each is a rare drop of one kind of
enemy in one place. Made for Skies Eternal; its home is
https://github.com/bmfrench89/skies-eternal.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). It changes four enemies' drop lists and four unused weapon
records, so it holds no game data.

## The weapons

| Weapon | Wielder | Attack | Hit | Extra | Dropped in |
| --- | --- | --- | --- | --- | --- |
| Gale Crescent | Aika | 74 | 125 | Quick +5 | the Temple of Pyrynn |
| Harpoon Arm | Drachma | 66 | 90 | Power +4 | the sewers below Valua |
| Heartbreaker | Gilder | 128 | 105 | a hit may confuse | Daccat's island |
| Prince's Sabre | Enrique | 176 | 100 | Will +8 | Glacia |

Each is a little better than what its wielder can buy by then, and no better than the next
town's. They sell for half their price (750, 600, 2,400 and 5,250 gold).

## How rare

One kind of enemy in each place carries its weapon (`drops.lua`). On the disc that enemy
already has a find of its own and a Moonberry in its drop list, with two rows to spare; the
weapon goes in the first spare row, so it comes when the enemy's own two do not: 4 in 100,
about one enemy in 26. The game gives one drop for each enemy beaten, so a battle against
three of them has three chances. The disc's own drops are left as they were.

Only random battles on foot are changed. The same enemy met elsewhere (in a battle the
story sets up) keeps the disc's list.

## How they look

The four are weapons 75 to 78, unused records on the disc (the bundled Smugglers' Hollow
mod uses 74), so no weapon of the game changes. In battle each looks like its wielder's
first weapon (Aika's Boomerang, Drachma's Artificial Arm, Gilder's Gilder's Own, Enrique's
Rapier), and the results screen shows its wielder's icon beside its name.

Their descriptions are longer than the short text the unused records share on the disc. The
fork keeps such a description in the text extension block (docs/game-tables.md), so this
mod needs a Skies Eternal build from this fork.
