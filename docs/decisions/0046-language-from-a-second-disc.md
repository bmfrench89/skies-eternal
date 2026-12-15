# 0046: Other languages come from a second disc layered over the US one

Status: accepted (2026-12-14); steps 1 and 2 below are done: field dialogue in French,
Spanish and German from the European disc ([docs/language.md](../language.md)). Step 3's
suffixed artwork is done too (2026-12-15): the files the European executable picks by
language are served under the US names (docs/language.md, "Pictures with words").

Players asked for French, German and Spanish, Endymion wants community translations and play
from the European disc alone, and the censored Japanese
content (Gilder's cigar, the liquor, the outfits) one day as well. The port is built for the
US disc (GEAE8P): its code is the US executable's, and it reads its data from the US
`main.dol` (decision 0005). The European disc (GEAP8P) carries English, French, German and
Spanish (no Italian); a Japanese Legends disc (GEAJ8P) would carry the uncensored content.

What the European disc is, measured on the two extracted discs (the research thread's plan,
2026-12-14): the US game with a language layer added. 4,455 of its 5,556 shared files are
byte-identical, and 99.3% of the executable's instructions line up once addresses are
masked. The layer is

- **dialogue:** 225 of the 258 field scripts (`field/*.sct`) hold all four languages, each
  line wrapped in a test of script byte 87 (`script_byte_variables[0x57]`: 0 English, 1
  French, 2 Spanish, 3 German), with messages named `Ms…`, `MFs…`, `MSs…`, `MGs…`. They
  decode with the US opcode table.
- **menu and item text:** `english.sot`, `french.sot`, `german.sot`, `spanish.sot`, 104 named
  string tables each, which replace strings the US executable holds.
- **text:** Windows-1252 single bytes (accents, `«` `»` around a speaker's name, 0x85 for an
  ellipsis) where the US text is ASCII with Shift-JIS punctuation, drawn from `FontData.EU`.
- **artwork:** per-language copies of the files with text drawn into them (`commandf.mld`
  beside `command.mld`, and so on).

**Decision:**

1. **The US disc stays the base; another disc is a content source.** The game code, its data
   and its timing stay the US disc's. A second disc, optional, is opened beside it (`--eu-disc`)
   and only lends files: aurora's DVD overlay serves them in place of the US disc's, as it
   serves mods' files (decision 0029), and new paths (`/FontData.EU`) as added files. The
   language's files go in first, so a mod's file and then `--files` still win.
2. **A language is an entry in a list, not a disc.** `--language <code>` picks it from the
   port's list of languages; nothing in the port assumes there are four. The European disc
   adds French, Spanish and German, each with the value its scripts test in byte 87 and its
   string table; a community translation is meant to join the same list from a mod (its
   own `.sot`-layout string table and script text tables), which the layers below read
   the same way. English is the US disc alone, whatever else is given, so the replay suite
   and every recording stay valid. A language whose source is missing (no European disc,
   checked by its id) is reported and the game plays in English.
3. **Testing stays on the US build.** The regression suite and the recorded sessions are
   English on the US disc. Other languages are tested where a run can reach them and ship
   marked as looking for testers (Endymion, 2026-12-14).
4. **The game code does not learn regions.** What the language changes is said where the game
   meets it, each marked `skies: language` and citing the European executable's function:
   script byte 87, the single-byte text path, the font file and its glyph lookup. The
   European executable is the reference for those changes and for the layout changes the
   translators forced; it is ported difference by difference, never decompiled whole.
5. **Nothing from either disc is committed.** `tools/language` reads the discs on the
   player's machine and writes under `build/`: the `.sot` reader, the map from `.sot` tables
   to the US executable's symbols (by matching `english.sot` against the US strings), and
   the classifier of the European files that differ from the US ones. What the port needs
   at run time it works out at run time from the two discs, as the retail data loader does.

**Steps** (each its own thread, each ending with a run compared against the European disc in
Dolphin):

1. This record and `tools/language`.
2. French, German and Spanish dialogue in the field: the second disc, the European scripts,
   byte 87, the single-byte text path and `FontData.EU`.
3. Menus and battle text: the string tables in place of the US strings, the fixed-width
   name fields (European names reach 18 characters where the US records hold 17), the
   messages event cuts ask for by name (`MF…`, `MS…`, `MG…`), and the suffixed artwork.
4. A layout pass against the European executable where text overflows.
5. The launcher's Language setting and the second disc's row, on every platform.
6. The European disc alone: a generated map from European addresses to US symbols, so the
   data can be filled from the European `main.dol`.
7. Japanese content: the same layer over a Japanese disc, with a curated list of what it
   restores (`config/content_jp.json`), the English script kept. Measured on 2026-12-14,
   the Japanese Legends disc (GEAJ8P) differs in its text and voices and not in censored
   content, so this step became two: a Voices setting of its own, English or Japanese,
   whatever the text's language (`--voices ja --jp-disc`, docs/language.md, "Voices"), and
   Japanese as a text language. Both open the Japanese disc through the same second-disc
   code (`src/features/language/disc_source.c`).
8. Community translations: a mod's string table and script text tables as a language of the
   list.

**Not covered:** Italian (not on any disc; a translation would go through the same string and
script layers), English from the European disc (the US disc already supplies it; whether
the wording differs has not been compared), dialogue mods in other languages (a mod written
against a US script does not apply to the European one; a mod will need to say which
language it edits), and the replay suite in other languages (European scripts are larger,
so disc timing differs; the suite stays English).
