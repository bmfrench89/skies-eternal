# Playing from the European disc

The port is built from the US decomp (GEAE8P), and it also plays from the European disc
(GEAP8P, *Skies of Arcadia Legends*, English, French, German and Spanish) on its own:
decision [0047](decisions/0047-european-disc-alone.md). Choose the European image in the
launcher, or pass it to `--disc`, as you would the US one. English is the default;
`--language fr`, `es` or `de` (decision [0046](decisions/0046-language-from-a-second-disc.md))
picks another of the disc's languages with no second disc.

Status: looking for testers. The opening plays through on the Mac against the US disc
frame for frame, apart from the European font. Two of the replay suite's
sessions run from it (the development notes, "Other languages and discs").

## How it works

At startup the retail data loader (`src/formats/retail_data.c`) hashes the disc's DOL.
The European DOL's SHA-1 (295a9fc9...) names the map `config/regions/GEAP8P.json`, and
`src/formats/region_dol.c` rebuilds the US layout of the executable's data from the
European DOL with it:

1. copy each run of data from its European address to its US address;
2. in those runs, turn every aligned word that is a European address into the US address of
   the same function or object (the map's segments), except the words listed under `keep`;
3. write the strings the European disc keeps in `english.sot`, by table and index;
4. write the pointer fixups.

The rebuilt data must hash to the map's `result_sha1`, or the game stops with a message
saying the disc could not be laid out as the US one. The loader then calls
`skies_language_use_eu_disc_as_primary()`, so the text uses `FontData.EU` and the European
single-byte text path even in English. `skies_retail_region` is `"GEAP8P"` from then on.

## The map

`tools/region/dolmap.py` makes the map from the two DOLs and the European `english.sot`. It
needs both discs, extracted (Dolphin's Extract Entire Disc, or `nodtool extract`):

    python3 tools/region/dolmap.py generate --us us/sys/main.dol --other eu/sys/main.dol \
        --sot eu/files/english.sot --id GEAP8P
    python3 tools/region/dolmap.py check --us us/sys/main.dol --other eu/sys/main.dol \
        --sot eu/files/english.sot --id GEAP8P

`generate` writes `config/regions/GEAP8P.json` (addresses only) and a report,
`build/regions/GEAP8P.md`, listing every US data object the rebuilt copy still gets wrong,
by class. `check` replays the loader's recipe and compares hashes. The build turns the maps
into C tables (`dolmap.py emit-c`). The module docstring explains how functions and data are
placed: masked instruction bodies, the addresses the matched code loads, pointers in placed
data, neighbours, content, and the record tables the European executable shrank when it
moved their names to `english.sot`.

What still differs after a map is generated is reviewed, not hidden. For GEAP8P it is
about 80 small objects: the names of records the game never uses (Japanese placeholders in
the US data, romanised ones in the European), a few strings the European release reworded
(disc-error and memory-card messages), and small constants.

the development notes ("Retail data and layouts") has how the crashes the first map
caused were found: a local hook copies US bytes over chosen ranges of the rebuilt data,
and bisecting the objects that still differ finds the one that matters.

## Limits

- Disc mods made with `tools/mods/disc_mod.py` write the US DOL by offset and do not apply to
  the European disc. Lua mods, `--tables` and cheats work.
- Replays recorded on the US disc drift on the European one from frame 371: its files sit
  elsewhere, so the drive timing finishes the opening's loads two fields sooner and the
  clock seed differs. The replay suite's sessions on this disc use their own frames.
- The map extractor does not know the `commonnametag` object kind 46 European ship-area
  maps use, so those maps cannot be exported as Lua yet.
- The European disc's own data files differ in places (four-language field scripts, some
  enemy and battle files). The US code reads them as the European game does where the port
  knows of a difference; report anything that looks wrong, with the screen and language.
- Every text label the US code reads is filled from the European disc (2026-12-15; twelve
  were empty before). Two font tables stay empty because the European font never reads them,
  and the disc-error screen's line positions come from the code, since that executable draws
  each message as one string. Where the European game words a text its own way the port shows
  that wording: three of the five disc-error messages, and the Wanted List's "? ? ? ?".
  Seen on screen: the five disc-error messages, the ship equipment list's "Cannot Change
  Equipment", the save list's "New file" and the crew list's question marks. Placed but not
  yet seen: the ship battle's message for a turn with no rounds, the Wanted List's question
  marks, some save screen messages, a card slot's letter, a text position in the shop, and
  the paths the title uses when its music stops early.
  `tools/region/test_maps.py` fails when a label empties (`KNOWN_GAPS` has the exceptions).
- The European release also shortens two labels in its English: the status screen says
  "Party Sp." and "MAXSp." where the US one says "PartySpirit" and "MAXSpirit". They are
  drawn in its own sprite sheet, not a fault of the map: Dolphin running the European disc in
  English shows the same two labels (2026-12-14).
- Its field menu's stats page said "Agile ll" in English, with a faint mark after "Quick" and "Hit%".
  That is the disc's own fault too, and Dolphin shows it (2026-12-29): one sprite layout (`HrsBin_Status.mll`) serves all four languages,
  cut 38 wide for the French words, and the English sheet has the next word within those 38. The port
  cuts the three to the US layout's 23, 30 and 31 (`src/features/language/european_labels.c`), in the disc's own English only.
- In the disc's own English the results screen said ".Q LEVEL UP!!" for "2 LEVEL UP!!" and ",w 1" for "X 1" beside an
  item (2.3.0, 2027-01-01): the code holds those full-width characters as Shift-JIS pairs, and the European text path reads
  one byte at a time. `skies_language_wide_character` (`src/features/language/language.c`) gives the plain character
  there. Seen on the Mac the same day; the US disc draws as before.
