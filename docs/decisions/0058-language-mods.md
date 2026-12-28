# 0058: Languages made by players

Status: accepted (2026-12-24), for 2.0.

A player's patch replaces the European disc's Spanish with Catalan, and its author asked whether
it could be used here. Two things were in the way. The port knew the languages of the three discs
and no others, so a translation had to take one's place. And the menus of a patched disc stayed
English, as the strings map (decision 0049) accepts only text whose SHA-1 it knows.

**Decision.**

1. **A language is a mod.** A folder in the scripts folder's `mods/` whose `mod.txt` has
   `language: <code> <name>` is a language in the list, chosen with `--language <code>`. Choosing it
   turns the mod on, after the others; when it is not chosen it does nothing, so several can be
   installed. It is not on the launcher's Mods page, where turning it on would mean nothing.
2. **It holds only its translator's words**, in UTF-8: dialogue by script and message name (the
   form `--extract-scripts` writes), menus by the string table and index of decision 0049, speakers
   by their English name. What it leaves out plays in English. Names and indices are the same on
   the US and the European disc, so one mod plays over either.
3. **One byte a letter.** The European text path (decision 0046) is used as it is. At start the port
   gives each letter the mod uses a byte (`text_page.c`): Windows-1252's keep theirs, others take
   the free ones, by how often they occur. The same mod always gives the same bytes, as a save
   state may hold text. 128 letters are enough for every Latin, Greek or Cyrillic alphabet but
   Vietnamese's, where the rarest lose an accent.
4. **The port draws the letters the font lacks** (`letters.c`), from Noto Sans Mono, fitted to the
   game's font. The game's own glyphs are used wherever it has them.
5. **Text nobody checked is checked as it goes in** (`region_text.c`, `apply_unchecked`). A menu
   text goes in place if it fits and moves to the extension block if not. The text drawing
   (`text.c`) asks for a string by its place, so whatever draws it finds the whole of it, and the
   place keeps what fits for code that copies the string. Only a text past `text_limit` is cut.
   One whose printf conversions are not the English one's stays English, because the US code
   passes the US arguments. (Until 2026-12-25 a text moved only where a pointer word or a
   `skies_language_string` in the reader was known to find it, and the rest were cut to their room.)
   A name longer than its column (the item lists, the shop's sell list, Vyse's title, the orders
   listed in a ship battle, a page's heading) is drawn with narrower letters. That is only for such text:
   `skies_language_fan_text` is 0 for a disc's own languages, which are drawn as before.
6. **A patched European disc is taken by the same road.** A disc whose main program has the retail
   header but other contents plays with its text put in by the rules of 5, and the log says so. It
   needs no list of known patches. A patch that puts its language in place of English works too, with
   that disc as the one the game runs from: when its `english.sot` is not the retail one, all of that
   file goes in (2026-12-25). Until then only 825 of the menus' texts came from it, those the
   European program lacks, and the rest stayed in the English that program still holds.
7. **Tools for translators** (`language_tools.c`): `--export-language`, `--check-language` and
   `--share-language`. The last leaves out what is still the disc's, so what people pass around
   holds no retail text. [modding/languages.md](../modding/languages.md) is their guide.

**Why not Lua patches over the converted scripts, as other mods are?** `--scripts` can already
replace a script's text file, but only for the US disc's scripts, all of a file at once, in the
disc's bytes, and with no menus. A language touches every script and should leave their logic
alone. The text form is the same, so a file moves from one to the other.

**Limits.**

- Letters of two bytes (Chinese, Korean) are not covered. The Japanese path (decision 0048) could
  carry them, with a font from the mod.
- Text runs left to right.
- Pictures with words are the mod's to bring, as files.
- The launcher's own words stay English.
