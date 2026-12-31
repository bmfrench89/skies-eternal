# Languages

The port plays in English from the US disc. French, Spanish and German come from the
European disc (*Skies of Arcadia Legends*, GEAP8P), layered over the US one
([decision 0046](decisions/0046-language-from-a-second-disc.md)): the game still runs from
the US disc, and the European disc lends the files that carry the language.

```sh
skies-eternal --disc us.rvz --eu-disc eu.rvz --language fr
```

| Code | Language | Needs |
| --- | --- | --- |
| `en` | English | the US disc (the default) |
| `fr` | Français | the European disc |
| `es` | Español | the European disc |
| `de` | Deutsch | the European disc |
| `ja` | 日本語 | the Japanese disc (`--jp-disc`) |
| `zh` | 中文 | the Japanese disc with the fan translation into Chinese on it (`--jp-disc`; "Chinese", below) |

Without `--eu-disc`, or with a disc that is not GEAP8P, the log says so and the game plays in
English. There is no Italian: the European disc does not carry it.

In the launcher, set European disc or Japanese disc under Disc & Setup, then Text language.
A language whose disc is not set is greyed. When the disc image itself is the European one
([european-disc.md](european-disc.md)), French, German and Spanish need no second disc. In
`launcher.ini` that is `eu_disc = <path>` and `language = fr` (`de`, `es`, `ja`, `zh`); a saved
language whose disc has gone plays in English.

**Looking for testers.** Most of the regression suite and all the recorded sessions are English
on the US disc; ten short sessions cover the other languages (the development notes, "Other
languages and discs"). Beyond those they are tested where a run reaches them; reports of text
that looks wrong, overflows its box or stops a scene are welcome on the Discord.

## Language mods

Any other code is a language made by a player: a mod in the scripts folder with a
`language: ca Català` line in its `mod.txt` ([modding/languages.md](modding/languages.md) is
the guide for making one, [decision 0058](decisions/0058-language-mods.md) the design). It
plays over the US disc and over the European one, and needs no second disc.

| Part | Where |
| --- | --- |
| Finding and reading the mod; its text into the scripts' messages | `src/features/language/language_mod.c` |
| Which byte each letter takes | `src/features/language/text_page.c` |
| The letters the game's font lacks | `src/features/language/letters.c`, `assets/language` |
| Its menus over the executable's strings, by decision 0049's map | `src/formats/region_text.c` |
| `--export-language`, `--check-language`, `--share-language` | `src/features/language/language_tools.c` |

A European disc that carries a fan translation in place of one of its languages plays with that
language chosen. The log says `spanish.sot is not the retail one: playing it as a fan
translation`, and counts the menu texts that were cut or left in English.

`--language <code> --check-language-scripts <file>` puts every field script through a mod's
text and says which did not compile back.

## Importing a disc

The European and Japanese discs only lend files, and few of them, so a player can import each
once and put the full image away. In the launcher, **Import what the game needs** under the
disc's row; without a window:

```sh
skies-eternal --import-discs ~/skies-discs --eu-disc eu.rvz --jp-disc jp.iso
skies-eternal --disc us.rvz --eu-disc ~/skies-discs/european.skiesdisc --language fr
```

`src/features/language/disc_import.c` copies the files any language or the voices take from
that disc, whichever is chosen now (`skies_language_borrows`, `skies_voices_borrows`), its
`main.dol` and its header into `<name>.skiesdisc` (in the launcher's case, in the `discs` folder
of the port's own folder). The file is a plain GameCube image with a short file table, so the
code that reads the original reads it unchanged. The copy is read back through nod and compared
with the original, byte for byte, before it takes its name, since the player may delete the
original on the strength of it. The port itself never deletes a disc image.
Measured on the Mac (2026-12-22): 580 files and 158 MB from the European disc, 2,312 files and
321 MB from the Japanese one, 1.3 s for both; the 13 replay sessions in other languages over the
US disc are identical from the imports and from the full images, as are 376 s of Japanese voices.

`tools/language/made_up_disc.py` makes disc images with nothing of the game in them and checks
what `--import-discs` keeps of them, to try the import on a system with no disc at hand.

The disc the game runs from can't be imported: nearly all of it is the game (1,418 of the US
image's 1,460 MB are files). An import chosen as that disc is refused, by a mark in the header's
unused bytes (0x200), which also holds `SKIES_DISC_IMPORT_VERSION`. **When the port starts to read
another file of a second disc, add it to `skies_language_borrows` or `skies_voices_borrows` and
raise the version**: older imports then say in the launcher and the log that they need importing
again. (The files only Chinese takes, added 2026-12-31, did not raise it: no version before could
play Chinese, so there is no import of that disc to be missing them.) The Dreamcast discs are read only by their own imports ([launcher.md](launcher.md)).

## Voices

The voices are a setting of their own, apart from the text: `--voices ja` plays the Japanese
cast from the Japanese disc (*Eternal Arcadia Legends*, GEAJ8P), with the text in whichever
language `--language` picks.

```sh
skies-eternal --disc us.rvz --jp-disc jp.iso --voices ja
skies-eternal --disc us.rvz --eu-disc eu.rvz --language fr --jp-disc jp.iso --voices ja
```

The Japanese Legends disc is the same game with Japanese text and voices: its scenes ask for
the same sound files by the same names (measured on the two discs on 2026-12-14: the 258
field scripts match once their text is set aside, and none of the executable's sound code
differs). So the Japanese voices are the Japanese disc's sound files served in place of the
US disc's, through the same overlay as a language's files (`src/features/language/voices.c`),
and the game's sound code plays them as it plays the US ones. Without `--jp-disc`, or with a
disc that is not GEAJ8P, the log says so and the English voices play.

What the Japanese disc's `/sound/` holds against the US disc's (1,799 files, the same names on
both, some in another case):

| Files | What they are | On the Japanese disc |
| --- | --- | --- |
| `141_l.dsp` to `661_r.dsp` (114) | the party's lines in battle | Japanese, at 37,800 Hz (US 22,050) |
| `b702xxxx` (164 of 278 differ) | the scenes' voiced lines | Japanese where the take differs |
| `ko00xx`, `f71000xx` streams | more voiced lines | some differ |
| `stv*`, `cr*` sample banks | battle voices | Japanese, with other sample ids |
| `e6*` enemy banks | enemy sounds | some at 44,100 Hz where the US disc has 23 or 33 kHz |
| other banks (`m*`, `f*`, `k*`, `s1000000`, `b7000000`) | effects | the same sounds, samples renumbered |
| `m01` to `m04` streams | the title and opening music | 44,100 Hz (US 22,050) |

MusyX numbers samples across every bank loaded at once, and the Japanese `stv` and `cr`
banks' ids land on ids the US `f7000000`, `f3` and `m` banks use, so a Japanese voice bank
beside a US effect bank could play the wrong sample. The Japanese voices therefore take all
of the Japanese disc's sample banks together, and its streams but the title music, which
stays the US disc's: music is not voices.

The enemy banks are the Japanese disc's as well, and 99 of their 279 differ in a song beyond
the renumbering: mostly padding, but 17 songs change notes or timing (`e6a002`, `e6d013`,
`e6e013`, `e6g027`, `e6h013`, `e6k004`, `e6k006`, `e6k026`, `e6n001`, `e6p001`, `e6t001`) and
46 only controllers or instruments (`e6e001`, `e6f027`, `e6m001`). One can be heard: in the
opening, while the Valuan ship closes in before the first battle, `e6a002`'s song 2 holds a
low note for about 20 seconds that the US song does not play. Dolphin running the Japanese
disc plays the same drone there and the US disc does not (2026-12-14), so it is the Japanese
game's own sound, kept as it is.

Some scenes and battles wait for a voice line to end, so with the Japanese voices, whose
lines run longer or shorter, they move on at other moments. The game plays the same, but a
recorded pad sequence made with the English voices drifts (s37 does, from its first scene):
the replay suite and the recorded sessions are English voices only.

The scenes' English text and the Japanese lines were timed for their own language; some
lines run longer or shorter than the text box's wait. Reports of a line cut off or a scene
that waits are welcome.

## What changes with a European language (step 2)

- **Field dialogue.** The European field scripts (`field/*.sct`) take the place of the US
  ones. Each holds all four languages, every line behind a test of script byte 87
  (`script_byte_variables[0x57]`: 0 English, 1 French, 2 Spanish, 3 German), which the port
  sets to the chosen language.
- **Text.** The European text is Windows-1252, one byte a character: accents, `«` and `»`
  round a speaker's name, 0x85 for an ellipsis. The text decoders read one byte a character
  (`src/engine/text/text.c`, marked `skies: language`), where English keeps the US disc's
  ASCII and Shift-JIS.
- **Font.** `FontData.EU` in place of `FontData.US`, with the European glyph lookup.
- **The dialogue box's text** starts 24 pixels higher (y 0x160 for 0x178), with the
  continue marker and the backdrop's bottom edge where they were, as the European
  executable draws them: French and German lines often take four lines, which at the US
  height run onto the box's edge.
- **Script heap.** The arena heap takes the European size (0x640000 for 0x600000): the
  four-language scripts are larger (`me250a.sct` unpacks to 1.4 MB against 0.84 MB).
- **The dialogue log and lip sync** read the single-byte text and its name brackets.
- **Pictures with words** are the language's own (below, "Pictures with words").

- **Menus, items, magic, battle and memory card messages** come from the European disc's string
  tables (below, "Menus and battle text").

## Menus and battle text

The European disc keeps its executable's text in `french.sot`, `german.sot` and `spanish.sot`.
At startup the port puts the chosen language's strings over the US executable's, by the map
`config/regions/GEAP8P-strings.json`: 2,680 strings and 1,623 pointers, as addresses and table
indices ([decision 0049](decisions/0049-european-menu-text.md)). The log says what it did:

```
GEAP8P: the executable's strings in fr: 2680, 625 of them in an extension block of 0xD350 bytes, and 1623 pointers
```

If the map does not apply to your discs (another build of either), the log says why and the
menus stay English. It works the same from the European disc alone.

- **Signs.** The multiplication sign in the shop, the ellipsis and the "? ? ?" of what is not
  found yet are the European executable's, which its font can draw.
- **Layout.** The labels the European executable moves by language are moved the same way: the
  level label (French "Niv" is three letters), the field menu's page heading, the bounty's
  labels and the width of the game-over screen's bar.
- **Words left in English** are the disc's own choice. The German tables keep many item, spell
  and place names ("Sacri Crystal", "Mid Ocean").

To add or fix a string: `tools/region/langmap.py generate` writes the map and a report of what
it matched (`build/regions/GEAP8P-strings.md`, which holds disc text and is not committed).
`langmap.py check` replays it from the discs. A string that only code reads, and that moves
because a translation is too long, must be read through `skies_language_string` or
`skies_language_text_at`; `tools/region/test_maps.py` names one that is not.

## Pictures with words

Some of the game's words are pictures: "Press Start" and the title menu, the battle command
ring ("Attack", "Guard"), the party window's level and HP labels, the field menu's stat names,
the save and shop screens' headings, the ship battle gauges. Each language's disc has its own
versions of those files, and the port serves the chosen language's in place of the US ones,
under the names the US code opens (`src/features/language/language.c`, `european_swaps` and
`japanese_swaps`). A file the language's disc lacks stays the US one, and the log says so.

The European game picks them by language itself, which says which files they are. Its
executable asks the console's language (2 German, 3 French, 4 Spanish, anything else English)
and adds a letter to the file's name, `f`, `g` or `s`, or picks by script byte 87 (read from
the European executable, 2026-12-15):

| US file | European file | What it holds | Picked in |
| --- | --- | --- | --- |
| `/title/ts900000.mld` | `ts900000<f,g,s>.mld` | "Press Start", New Game and Continue | `title_screen_setup` |
| `/title/warning.mld` | `warning<f,g,s>.mld` | the boot warning (the US code loads it but draws nothing) | `title_state2_load_boot_models` |
| `/battle/command.mld` | `command<f,g,s>.mld` | the command ring | `aram_cache_fill_step` |
| `/battle/pcwindow.mld` | `pcwindow<f,g,s>.mld` | the party window | `aram_cache_fill_step` |
| `/battle/stsicon.mld` | `stsicon<f,g,s>.mld` | battle status icons | `battle_shared_model_load` |
| `/field/stsicon.mld` | `stsicon<f,g,s>.mld` | ship battle status icons | `ship_shared_model_load` |
| `/field/HrsBin_sbp.mll` | `HrsBin_sbp<f,g,s>.mll` | ship battle gauges | `ship_gauge_group_load_resources` |
| `/field/Sprite00.mld` | `Sprite00<f,g,s>.mld` | the field menu's sprites | `menu_sprite_model_load` |
| `/field/save_hrs.mll` | `save_hrs<e,f,g,s>.mll` | the save screen | `save_menu_load_shared_resources` |
| `/field/shop_hrse.mll` | `shop_hrs<e,f,g,s>.mll` | the shop | `shop_screen_task_step` |
| `/field/ts000110.gvr` | `ts000110<f,s,g>.gvr` | the texture `capture_reload_texture` loads, by byte 87 | `capture_reload_texture` |
| `/ending/sr.mll`, `srok.mll` | `sr1` to `sr3`, `srok1` to `srok3` (French, Spanish, German, by byte 87) | the ending's pictures | `ending_task_step` |

Every European language also takes the European sprite layouts these pictures were drawn
for: the battle menus' `/battle/hrsbincw.bin` and the field menu's `/field/HrsBin_Status.mll`
(with the US layout, French "Volonté" showed as "Vo"). Two maps' European scripts pick a
model by language themselves, so their models come from the European disc too: the game-over
screen's (`a090a0.mld` to `a090a3.mld`) and the title's attract scene (`a297ae.mld`,
`a297af.mld`, `a297ag.mld`, `a297as.mld`). Without them the game-over screen crashed in every
European language over the US disc (four French runs of four, 2026-12-15); it now reads
"FIN DE JEU" and "SPIEL VORBEI".

From the European disc alone the same files are served from that disc under the US names.
English from it is served the European English `save_hrse.mll` as `save_hrs.mll`, the name
the US code opens (the disc keeps the US file under that name, but the European game never
draws it). The field menu from the European disc alone crashed before this, in every
language: the European executable keeps `/field/Sprite00` without its letter and `.mld`, so
the region map had nothing to put in the US path, and `menu_sprite_model_load` now falls back
to the US name when the path is empty.

Japanese takes the Japanese disc's versions of the same files at the same names, with the
layouts that go with them (`hrsbincw.bin`, `hrsbinpcwin.bin`, `HrsBin_Status.mll`) and the
battle cursor (`btlcursor.mld`). The Japanese shop already comes from the text map, which
gives the US code the Japanese name `shop_hrs.mll` (the US disc's copy of it is the Japanese
one, unused by the US game).

The ending's last page is the one place the pictures' shape differs: the Japanese file cuts its
first and third verses into three 128x128 images each, where the others have two of 256x256. The
Japanese executable has its own drawing for them, which `ending_draw_japanese_verse` repeats
(`src/game/menus/ending.c`); with the US drawing the verses came out cut off and twice the size.
The credits' names are in `/ending/staff.mld`, which stays the US disc's in every language: each
release credits its own staff, and the Japanese one lists the Japanese voice actors, where the port
plays the English voices unless `--voices ja` asks for the others.

"Time", on the field menu's first page, and the Japanese results' "ＮＥＸＴ" are those games' own:
the European and Japanese releases show them so (Dolphin, 2026-12-14).

### Pictures inside a model

Some pictures with words sit among the other textures of a map or a battle model, where the whole
file cannot be lent: a Japanese battle model's other textures are smaller than the US ones, and a
map has the scene around it. The port takes the picture alone. As a model file's textures are
registered, `skies_language_word_pictures` (`src/features/language/word_pictures.c`) reads the
picture from the language's disc and puts it over the US one in the loaded file. English from the US
disc keeps the US pictures. A mod's own version of such a picture is replaced too in those languages.

- **Name tags.** The name beside an enemy's or a party member's health in battle is a 64x64 texture
  named `ts10CNNN` in `/bchara/m<a,b,g>NNN.mld` (C is 1 for `ma`, 2 for `mb`, 3 for `mg`; some are
  named `tse0CNNN`), with the portrait above and the name below. The status window cuts the name out
  of it, with the same code in the US, European and Japanese executables
  (`status_window_draw_layout` 0x8021C62C). Of the 177 tags on the US disc, the Japanese disc has a
  Japanese one for all but one unused leftover, and the European disc has 36 of its own: the first
  enemies are "Soldier" on the US disc, "Ferratus" on the European one in all four languages, and
  "軍艦兵" on the Japanese one.
- **Ships' names in a ship battle.** `ts104NNN` (the party's) and `ts105NNN` (the enemy's) in the
  battle maps `/field/a5NNa.mld`: "Barbenoire", "Barbanegra", "ブラックベアード". The Raja's
  (`ts105030`, battle 537) is stored in another texture format than the rest, so a first comparison of the discs
  passed over it. All 37 that show in a battle were seen in Japanese (2026-12-15).
- **The world map's region names.** `ts004011` and `ts004012` in `/field/sekai2NN.mld`: "Océan
  Central", "オーシャン". The place names drawn on the chart itself are English on all three discs.
- **Captions, in Japanese only.** `ob1001` to `ob1022`: the admirals, the Empress and Enrique as they
  are introduced, the ships' name plates, and the title demonstration's opening text; and the sonar's
  "rest" (残り). All were seen in runs, and the sonar's beside Dolphin's (2026-12-15). The European disc
  keeps the US ones.
- **The ending's last card.** `ts009012` in `/ending/staff.mld`: "Fin" and "Ende". The Japanese one
  says "End", so the US "the End" stays.

The European disc holds its own as four textures, `xxx_0tsNNNNNN` to `xxx_3tsNNNNNN` (English, French,
Spanish, German, as byte 87 counts them). Its models name the first, and the European executable puts
the chosen language's picture over that one as it registers the file (0x8022AD00 and 0x80229AD4); the
port does the same when it runs from the European disc alone, where these stayed English before. Most
of the German ones are the English pictures on the disc itself.

The table in `word_pictures.c` came from comparing every texture of the three discs' files
(2026-12-14). What else differs is not words: scenery, effects and the title's clouds.

## Japanese

Japanese text comes from the Japanese disc (*Eternal Arcadia Legends*, GEAJ8P), over the US
disc's code, scripts and data
([decision 0048](decisions/0048-japanese-text.md)):

```sh
skies-eternal --disc us.rvz --jp-disc jp.iso --language ja
skies-eternal --disc us.rvz --jp-disc jp.iso --language ja --voices ja
```

In the launcher, set Japanese disc (Disc & Setup) and Text language: Japanese. In
`launcher.ini` that is `jp_disc = <path>` and `language = ja`.

What changes:

- **Font.** `FontData.jp` is lent from the Japanese disc and draws the JIS level 1 kanji. The
  text heap and font buffer take the Japanese executable's sizes.
- **Dialogue.** Each field script keeps its US logic and takes the Japanese script's text,
  message by message, as it loads. `--check-language-scripts <file>` reports every script.
- **Dialogue log.** The log reads the Japanese text and speakers' names, and draws them in a
  Japanese typeface of its own ([dialogue-log.md](dialogue-log.md), "Japanese").
- **Message window.** It uses the Japanese layout: text from x 0x44, a character every 2
  frames (English types one a frame), and a narrower choice bar.
- **Menus, items, magic, battle messages and descriptions.** These come from the Japanese
  executable, through `config/regions/GEAJ8P-text.json`, applied to the US data at startup.
  If that map does not apply to your discs (another build of either), the log says so and
  the game plays in English.

What stays English (known gaps):

| Where | What |
| --- | --- |
| Save screen | "The file is corrupt and must be deleted." (the Japanese game has no such line) |
| Memory card | Three lines about a card without room for a new save (the Japanese title screen has one message where the US one has five) |
| Field | Three signs the US release added: the Dumpling Rock, the Penguin and the Grieving Prince Statue |

Until 2026-12-31 the short words the US compiler put in `.sdata2` stayed English: the shop's
"Buy", "Sell", "Exit", "Total", "Owned" and "Gold", the field menu's "Items", "Magic", "Journal"
and "Options", the options' values, "Yes" and "No", and the shorter spells, attacks and
discoveries. The map now takes each from the same place of the Japanese table that points to it.
So did "Slot A", "Slot B", "New file" and "No file found." on the save and load screens, the
shop's "Equipped" on the page after buying gear, and the Mp of the field menu and the shop, which
the Japanese game calls Kp (its battles, whose words are pictures, said so already). The code reads
those by address, so the map places them by hand.

Until 2026-12-14 the battle banners ("Attack", "Critical Hit"), the results' "Total Exp.", four
discovery descriptions and a few names stayed English as well. The map now places them by hand
where only code reads them (`PLACED` in `tools/region/textmap.py`), and otherwise by the
Japanese word that stands for the pointer to them.

Lines in Japanese are laid out by the US menus. A long name can fill its box.

The message window types a character every 2 frames in Japanese (1 in English). A press of A
while a page types shows the rest of it, though, and the Japanese script fits the same
scene in fewer pages. So a scripted route (`tools/routes`), which presses A at fixed
frames, runs ahead in Japanese rather than behind. The opening route, measured on
2026-12-14:

| Moment | English | Japanese |
| --- | --- | --- |
| Alfonso's first line | 3,600 | 3,600 |
| "Fire!" | 4,100 | 4,000 |
| First battle starts | 8,901 | 8,421 |
| Second battle (the deck soldiers) | 16,994 | 16,814 |
| Third battle | 21,386 | 21,168 |

After the third battle the route's presses no longer land on the same pages in Japanese.

## Chinese

Chinese text comes from a fan translation of *Eternal Arcadia Legends* into Simplified Chinese, an
image of the Japanese disc with the translation written over it. The GameCube version was published
by **鸿辉社**, based on **SGGG**'s translation of the Dreamcast game; all the Chinese is theirs. The
port holds none of it and doesn't come with it: the player has the disc image and gives it as the
Japanese disc ([decision 0064](decisions/0064-chinese-disc.md)).

```sh
skies-eternal --disc us.rvz --jp-disc cn.iso --language zh
```

In the launcher, set it as the Japanese disc (Disc & Setup), and Text language: Chinese. The line
under the disc says when it is the translation. `--language ja` with that disc plays Chinese, as
there is no Japanese text on it; `--language zh` with the Japanese disc itself says so in the log
and plays English. `--voices ja` works from it.

It works as Japanese does (above), with these differences:

- **The font says what a code means.** The disc is still GEAJ8P and its text is still two-byte
  codes, but `FontData.jp` holds Chinese characters in an order of its own from 0x8890 on. It is
  also how the port knows the disc: 54 of its characters, by the CRC-32 of their glyphs
  (`src/features/language/chinese_disc.c`).
- **The executable is not the one the text map names.** The translation changed words in place, so
  the map's addresses hold. The port checks the header the two share, then that every text it lays
  over the US one ends, and cuts one that would run on (none does on the disc looked at).
- **27 words the translation left in Japanese**, which its font draws as nonsense (the crew's
  posts, ship parts), are written in Chinese by the port, with the disc's own characters.
- **More pictures.** The shop's, the discovery message's, the name tags of a scene's people and the
  title demonstration's captions are lent as whole files.
- **The dialogue log** draws the disc's own characters ([dialogue-log.md](dialogue-log.md)).

Seen in Chinese (2026-12-31): the opening and its first battle, a ship battle, the shop, the field
menu's pages, the journal, the wanted list, saving and loading, the ending, and the title
demonstration. Known gaps:

| Where | What |
| --- | --- |
| Ship battles, the sonar | The enemy ship's name and the sonar's count label are Japanese: those pictures are Japanese on the disc itself |
| What stays English | As in Japanese, above |
| Proofreading | Nobody who reads Chinese has checked the port's own 27 words, and none of it was compared with the disc in Dolphin |

## Mods and the scripts folder

The European files go onto the disc before the mods' files, so a mod's file of the same
path, and `--files`, still win. `--scripts` (the field scripts as Lua) was converted from the
US disc, which holds English alone; with a European language the field scripts are the
European disc's and the Lua is not used (the log says so). A dialogue mod written against a
US script does not apply to the European one.

## Tools

`tools/language/language.py` reads the language layer from your extracted discs, writing
only under `build/`:

- `tables <file.sot>`: a string table file's tables.
- `dump --eu <dir>`: every language's tables as JSON.
- `map --us <dir> --eu <dir>`: where each `english.sot` table's strings live in the US
  executable, by symbol, and which pointer tables point at them (step 3's starting point).
- `classify --us <dir> --eu <dir>`: the field and battle-character files the European disc
  changes, sorted into textures, records, model data and text; and the European-only files
  with the US file each one translates.
