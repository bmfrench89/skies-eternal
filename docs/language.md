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

Without `--eu-disc`, or with a disc that is not GEAP8P, the log says so and the game plays in
English. There is no Italian: the European disc does not carry it.

In the launcher, set European disc or Japanese disc under Disc & Setup, then Text language.
A language whose disc is not set is greyed. When the disc image itself is the European one
([european-disc.md](european-disc.md)), French, German and Spanish need no second disc. In
`launcher.ini` that is `eu_disc = <path>` and `language = fr` (`de`, `es`, `ja`); a saved
language whose disc has gone plays in English.

**Looking for testers.** The regression suite and the recorded sessions are English on the US
disc, and stay so. The other languages are tested where a run reaches them; reports of text
that looks wrong, overflows its box or stops a scene are welcome on the Discord.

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

Menus, item and battle text, the translated artwork (the battle command window, the title
screen and the rest) and the layout changes the translators made come in later steps; until
then they stay English. Text the US executable writes with Shift-JIS punctuation (menus)
can show the wrong character in a European language until its strings come from the
European string tables (step 3).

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
- **Message window.** It uses the Japanese layout: text from x 0x44, a character every 2
  frames (English types one a frame), and a narrower choice bar.
- **Menus, items, magic, battle messages and descriptions.** These come from the Japanese
  executable, through `config/regions/GEAJ8P-text.json`, applied to the US data at startup.
  If that map does not apply to your discs (another build of either), the log says so and
  the game plays in English.

What stays English (known gaps):

| Where | What |
| --- | --- |
| Battle | The command ring's labels and the banner above it ("Attack", "Focus", "Critical Hit"): pictures. |
| Battle | Enemy name tags ("Soldier"): pictures in each enemy's model. The Japanese game writes them as text from the enemy record, in code the US build does not have. |
| Battle results | "Total Exp." |
| Battle | "Stand-by", "Do nothing", "Blast Charge" |
| Menus | The title art of each menu, and other pictures with words. |
| Items | "Moonberries" (the moonberry count), three ship-item descriptions, one figurine description |
| Shops, map | "Bazra's Weapons", "Maw of Tartas", "Dancing Lights", the Dumpling Rock sign |
| Discoveries | Four descriptions the Japanese executable lays out differently |
| Memory card | "Slot A", "Slot B", and a few error messages (corrupt file, formatting failed, continue without saving) |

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
