# 0048: Japanese text from the Japanese disc, over the US one

Status: accepted (2026-12-14). Released as looking for testers. The replay suite stays
English on the US disc, as with the European languages (decision 0046's testing note).

Decision 0046 layers other languages over the US disc from a second disc. The European disc
lends French, Spanish and German by whole files, because its executable and scripts were
built to carry all four. The Japanese disc (*Eternal Arcadia Legends*, GEAJ8P) is different.
It is the US game's twin, with Japanese where the US has English, in the same places:

- **Executable.** 6,972 of 7,115 functions have the same body. 80 differ in behaviour; most
  are text drawing, the message window and menu layout. 9,232 of 9,303 data objects pair
  with US ones.
- **Field scripts.** All 258 decode with the US opcode table and name their messages the
  same way (entry names such as `M01100009`). Three names are US-only and unreferenced; six
  are JP-only. Nine scripts differ in logic, five of them through US fixes (me002c, me532a,
  me547a, me562a, me579a).
- **Files.** No other data file carries text the game draws, except the font, `FontData.jp`.
  It has 8 tables, 0xE3860 bytes, and JIS level 1 kanji.
- **Text drawing.** The Japanese executable searches 25 glyph ranges (the US four, then 21
  for the kanji). It drops the US 0x8890 cutoff and gives the text heap 0x120000 bytes, not
  0x70000. Its message window starts the text at x 0x44 (US 0x20), types a character every
  2 frames (US 1) and draws the choice bar 0x1F8 wide (US 0x240).

**Decision.** `--language ja` (with `--jp-disc`) keeps the US code, scripts and data. It
takes only the text from the Japanese disc, in four places, each gated on
`skies_language_japanese()` and each citing the Japanese address of what it copies:

1. **Font and text drawing** (`text.c`, `boot.c`, `message_window.c`).
   - The Japanese disc lends `FontData.jp`.
   - `text_find_glyph` finds a kanji in tables 2 to 7. The glyph is computed from the
     Shift-JIS layout (192 glyphs a lead byte from trail byte 0x40; the first lead byte
     starts at 0x90) and the font's own table counts. This replaces carrying the
     executable's 21-entry table, and gives the same glyph for every code from 0x8890 to
     0x9872.
   - The cutoff goes, and the font buffer and text heap take the Japanese sizes.
   - The message window takes the Japanese x, typing delay and bar width. Two Japanese
     sizes stay US because the US ones hold them: the speaker-name copy (JP 0x14, US 0x30)
     and the window block (JP 0x80, US 0xB8).
2. **Field scripts** (`field_hook.c`, `skies_field_script_language`).
   - As each script loads, it is decompiled (decision 0024).
   - Each named message takes the text of the Japanese script's message of the same name.
   - The inline `print_text` strings take the Japanese ones when both scripts have as many.
   - The script is then compiled again.
   - The US logic and fixes stay. Lending whole Japanese scripts would have undone the five
     fixes. The splice is about 150 lines and does not touch the interpreter.
   - `--check-language-scripts` measures it: all 258 scripts splice, with 25,344 messages
     and 57 inline texts. Three messages stay English, the US-only names nothing
     references. A load costs at most 122 ms (me250a).
3. **Executable text** (`tools/region/textmap.py`, `config/regions/GEAJ8P-text.json`,
   `src/formats/region_text.c`). The map holds addresses only, like decision 0047's.
   - **Pairing.** Text objects (all-text bytes in .rodata, .data or .sdata, which no swap or
     host layout reads as numbers) pair through dolmap's alignment.
   - **In place: 863 objects.** These are Japanese strings that fit their US object's room.
     The record tables' name fields and kana sort keys also go in place.
   - **Extension block: 621 strings.** These are too long for their object. They go into
     a block the port allocates at guest 0x80360000 (0x11818 bytes). That address is past
     the US image (0x8034D4C4) and below MEM1's guest addresses (0x90000000).
     `retail_data.c` resolves the block both ways.
   - **Pointer fixups: 656 words.**
   - **Code readers.** The code addresses some of the moved strings directly (49 in the map).
     It reads them through `skies_language_string` at each of their read sites.
   - **Left English: 11 objects** (below), each listed in the map with its reason. One is
     kept US on purpose: the memory card file's name (the Japanese game saves as
     `EA_LEGEND`; with it, Continue found none of the player's `SA_LEGENDS` saves).
   - **Printf check.** An object whose printf conversions differ from the US one's stays
     English, because the US code passes the US arguments.
   - **Applying it.** The loader applies the map to the US DOL before the retail data
     loads. It checks the Japanese DOL's SHA-1, the US DOL's and the result's (the patched
     data sections, then the block). If any differs, `--language ja` plays English and the
     log says why.
4. **Launcher.** A Text language row (English or Japanese) needs the Japanese disc. The
   launcher's fonts have no kanji, so the choice reads "Japanese".

**Limits** (docs/language.md, "Japanese"):

- **Pictures with words** come from the Japanese disc. The enemy name tags do too since
  2026-12-14. This record said the Japanese executable writes them as text; it does not: its
  code is the US one's, and the Japanese models hold Japanese tags (docs/language.md, "Pictures
  inside a model"). The title menu, the command ring, the party
  window and the field menu, are lent from the Japanese disc with the sprite layouts that
  go with them (2026-12-15, docs/language.md "Pictures with words"); the US code draws them
  as they are, so no Japanese layout code was needed.
- **A few executable strings stay English**, because the Japanese executable has no such text:
  "Slot A"/"Slot B", the corrupt-file message, three lines about a full card, the three signs the
  US release added, and debug strings (11 objects, each listed in the map). The battle banners,
  "Total Exp." and the other text listed here before were placed on 2026-12-14
  (docs/language.md, "Japanese").
- **Menu layout is the US one.** Positions were tuned for English, so a long Japanese name
  can crowd its box.
- **Timing changes.** The window types at 2 frames a character, but the Japanese script
  uses fewer pages, so a frame-timed route (`tools/routes`) runs ahead: the opening's first
  battle starts at 8,421 rather than 8,901.

**Rejected.**

- **Running the Japanese executable's data whole** (a decision 0047 map for GEAJ8P). Its
  data is laid out for its own code, and the menu layout differences would come with it.
- **Lending whole Japanese scripts.** This loses the US fixes.
- **Committing the Japanese glyph-range table.** That is DOL data, and the table follows
  from the font.
