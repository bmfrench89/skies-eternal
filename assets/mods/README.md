# Bundled mods

Each folder here is a mod the game ships, built into the program and written into the
player's scripts folder, turned off, on start (src/features/modfiles/bundled_mods.c;
docs/modding/disc-mods.md "Bundled mods"). A folder holds `mod.txt` (`name:`, `author:`,
`link:` to the original's page, `version:`, `starts: off`; the launcher shows the author
and a button to the link), `README.md` (who made it, with links to the original's pages, and what it changes), `LICENSE.txt`
(its author's, when the original has one) and the mod's Lua. Raise `version:` whenever a mod's files change, or
players keep the old copy. Files directly in this folder, like this one, are not shipped.
