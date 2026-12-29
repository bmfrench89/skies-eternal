# Bundled mods

Each folder here is a mod the game ships, built into the program and written into the
player's scripts folder, turned off, on start (src/features/modfiles/bundled_mods.c;
docs/modding/disc-mods.md "Bundled mods"). A folder holds `mod.txt` (`name:`, `author:`,
`link:` to the original's page, `version:`, `starts: off`; the launcher shows the author
and a button to the link), `README.md` (who made it, with links to the original's pages, and what it changes), `LICENSE.txt`
(its author's, when the original has one) and the mod's Lua. Raise `version:` whenever a mod's files change, or
players keep the old copy. Files directly in this folder, like this one, are not shipped.
For players, there is an [illustrated guide](../../docs/mods-guide.md) to this fork's mods.

## Flags and numbers each mod uses

No disc script uses flags 0xC00 to 0xDFF, so the mods share that range. Two mods that use the
same flag break each other when both are on, so give a new mod a range of its own and add it here.
The same goes for the other numbers.

| Mod | Flags | Route | Story-battle rows | Battle stage | S-move |
| --- | --- | --- | --- | --- | --- |
| Sky Sanctum | 0xC00 to 0xC18, 0xC30 to 0xC35 | 360 | 247 to 254 | the disc's | 62 |
| Smugglers' Hollow | 0xC20 to 0xC24 | 361 | none | none | none |
| Twin Dragon Pagoda ([the plan](../../docs/twin-dragon-pagoda.md)) | 0xD00 to 0xD3F | 362 | 255 | 200 | 63 |
| The Crewless Ship ([its page](../../docs/crewless-ship.md)) | 0xC40 to 0xC7F, and 0x7F0 to 0x7F3 while in a room | 363, ship battle 584 | 256 to 262 | 201 | none |

Until Sky Sanctum 16 the Six-Moon Ring kept its rounds in 0xC20 to 0xC25, Smugglers' Hollow's
flags: a trial cleared the Fang's flag and the rounds it won set it.
