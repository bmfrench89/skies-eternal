# 0049: French, German and Spanish menus from the European disc's string tables

Status: accepted (2026-12-14), as step 3 of decision 0046. The replay suite stays English on
the US disc but for a few short sessions (the development notes, "Other languages and discs").

With a European language, the dialogue, font and pictures came from the European disc, but the
menus, items, magic, battle messages and memory card messages stayed the US executable's
English. The European executable has no such text of its own: it reads it from four files on the
disc, `english.sot`, `french.sot`, `german.sot` and `spanish.sot`, which hold the same 90 or so
named tables with the same strings at the same places. The US executable has that text in its
data, where the port's code reads it by label or through pointers.

**Decision.** As with the Japanese text (decision 0048), the US code stays and only the text
changes, in the US data before the game reads it. `tools/region/langmap.py` writes
`config/regions/GEAP8P-strings.json`: which table string each US string is, as addresses, table
names and indices, never text. The loader (`src/formats/region_text.c`) applies it with the
chosen language's `.sot` file.

1. **One map, three languages.** The English table says which string a US string is, and the same
   table and index hold it in each language. 2,680 strings and 1,623 pointers are mapped.
2. **How a string is matched.** By its English text, once punctuation is written the same way in
   both. A pointer table whose words line up with a string table's indices settles which of
   several equal strings it is, and which string a reworded one is. The record tables (items,
   magic, weapons) line up by record. What is left is in the tool's `CHOSEN` table, each row with
   its reason. 37 texts are not in the tables; the European executable holds them itself, and the map gives their
   addresses there.
3. **Where a text goes.** In place when it fits the US string's room, else into the extension
   block that decision 0048 added (guest 0x80360000). Which strings fit differs by language, so
   the loader decides it, by the rule the tool uses. Pointers follow their text.
4. **Strings the code reads directly.** 40 strings that move in some language are reached by no
   pointer. The code reads those through `skies_language_string(label)`, or, where the port
   holds the string as a literal, `skies_language_text_at(address, "literal")`.
   `tools/region/test_maps.py` fails when one of them has no such read.
5. **Punctuation.** The US strings write some signs in Shift-JIS (the ellipsis, the
   multiplication sign, full-width digits, the question marks of what is not found yet). The
   European font draws one byte a character, so `×` came out as `~` and `？？？` as `H H H`. Those
   strings take the European executable's bytes.
6. **Layout.** The European executable moves a few labels by language, through its language getter
   at 0x801DD188. The port makes the same shifts in the same places, each marked
   `skies: language`: the level label and the page label in the field menu's party panel, the
   level label and the "Owned" label in the shop, the equipment detail's labels, the "Missed" and
   "Gone" badges on the left of a ship battle, and the game-over bar's width. Some labels touch in the
   European game too ("IngénieurActif" on Change Crew), and stay as they are there.
7. **Proof.** For each language the map records the SHA-1 of the patched data and the block, over
   the US disc's executable and over the one rebuilt from the European disc alone (decision
   0047). The loader refuses anything else, says so in the log and plays the menus in English.
   `langmap.py check` replays the recipe from the discs, and compares each literal in the sources
   with the US executable's string at its address.

**Why not read the `.sot` tables at run time, as the European game does?** Every read site of
every menu would have to change from a US string to a table and an index. Replacing the data
leaves the code alone but for the 40 strings above, and English runs the same bytes as before.

**Limits.**

- A translation is as good as the disc's. The German tables keep many item and spell names in
  English ("Sacri Crystal"), and so does the port.
- A printf string whose conversions differ from the US one's would stay English, because the US
  code passes the US arguments. None does today.
- Enemy name tags and ships' names are pictures in model files, which this map does not cover; the port takes
  them one by one (docs/language.md, "Pictures inside a model").
