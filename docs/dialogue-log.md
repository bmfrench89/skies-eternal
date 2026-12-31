# Dialogue log

`--dialogue-log` (launcher: Prototypes, "Dialogue log"; off by default) keeps the lines the
dialog box shows, with who said each, and opens them over the game:

| Controller | Keyboard | What it does |
| --- | --- | --- |
| Back (Select on a PlayStation pad, View on an Xbox pad or a Steam Deck) | Backspace | Opens the log, scrolled to the newest line; again closes it |
| Up and Down (D-pad or stick) | T and G, or the arrow keys (the default layout) | Scroll |
| L and R | Q and W | A page up or down |
| B | Z | Close |

The mouse wheel scrolls too. The log keeps the last 400 messages; a speaker's name shows
when the speaker changes, a choice the game asked for shows in blue, and a line that
repeats the one before it exactly (a locked door tried four times) is kept once.

## Kept with each save

The log belongs to the save, so coming back to a game weeks later and loading it shows the
lines that led up to that save (what to do next, where to go):

- Each save made with the option on writes the log as it stands to
  `<user folder>/Dialogue log/<id>.txt` and puts a tag in the save: `DLG1` and the 64-bit
  id at +0x2360 of the save image, bytes the game never reads or writes (after
  `--load-where-saved`'s block, [saves.md](saves.md)). The save loads as before on the
  console and in Dolphin, which ignore those bytes.
- Loading a save (Continue, or a load in play) replaces the log with that save's. A save
  without a tag (made before the option was on, or in Dolphin), or whose file is gone,
  starts with an empty log.
- A New Game starts with an empty log.
- Every save gets a new id, so loading save 3 and saving to save 5 leaves save 3's log as
  it was. The folder keeps the newest 400 logs (about 30 KB each at most); a save that has
  gone 400 saves without being saved over loses its log, and starts empty.
- Lines spoken after the last save are gone once the game quits, as the progress is.
- Copying a save to another machine takes its log only if the `Dialogue log` folder goes
  with it.

## What it changes

Nothing in the game. `src/features/dialogue/dialogue_log.cpp` keeps its own copy of each
message in host memory and reads nothing else of the game's, so the game's state and its
random chain are untouched.

While the log is open the game sees controller 1 released, as it does while the cheats
menu is open: a scene waiting for the button waits, one running on a timer runs on (its
lines join the log as they come), and Vyse stands still. When the log closes, the game
gets the controller back once every button is let go, so the B that closed the log never
reaches the game. `--record-pad` writes the controller as the game saw it, so a session
played with the log open replays the same without it.

Back and Backspace open the log only where nothing else has them: a controller that maps
Back to a GameCube button (a Switch Online GameCube controller gives it Z), a GameCube
controller on an adapter (which has no spare button), and a keyboard layout the player
set up with Backspace in it leave them to the game. On those, the keyboard's Backspace (or
a second controller's Back) still opens the log.

## How it gets the lines

The dialog box (`message_window`, src/engine/text/message_window.c) takes one message at a
time from the field's queue (`message_window_take_posted`), once the message before it has
closed, and parses it into a list of nodes: runs of text, and control nodes for the
backslash codes ([field-scripts.md](field-scripts.md) has the table). With the option on,
`dialogue_log_note` walks the nodes the game has just made for the message, from its start
node to its end node, and hands the log the speaker nodes (`\h(name)`, the name between
the Shift-JIS brackets 《 》, a full-width space for a box with no name), the text runs and
the page breaks (`\e`). A speaker who takes over in the middle of a message starts a line
of their own. A choice box (`message_window_take_posted`'s second kind) comes the same way.

The English text is ASCII with some Shift-JIS punctuation (full-width spaces, the ellipsis,
quotes and the like); the launcher's fonts have Latin-1 only, so those are shown as their
ASCII equivalents. A character the table lacks is left out and logged once
(`skies::dialoguelog`, "a character the log cannot show"); add it to `shift_jis()` when one
turns up. The European languages' text is Windows-1252, one byte a character. The box's own
line breaks are kept.

The log is drawn with ImGui before each frame ends (src/host/vi.c), in the launcher's
Fredoka and IM Fell when the launcher loaded them and in ImGui's default font for a run
started with `--disc`.

### Japanese

With Japanese text ([decision 0048](decisions/0048-japanese-text.md)) every two-byte code
goes to Unicode through Microsoft's code page 932 (`skies_shift_jis_unicode`,
src/features/language/shift_jis.c), so the kana, kanji, full-width letters and marks, and
the speakers' names in kana, all come through. The table is generated from Python's cp932
codec by `tools/language/shift_jis.py table`, and its test checks the committed copy.

The launcher's fonts have no Japanese, so the log has a font of its own with Japanese:
Fredoka Medium with M PLUS Rounded 1c Medium (a rounded Japanese typeface, like Fredoka)
merged in for every character the table gives, about 3,600: kana, JIS level 1 kanji (all
that `FontData.jp` draws), and the full-width marks. `tools/language/shift_jis.py font` cuts
the typeface down to those (assets/launcher/README.md). `skies_dialogue_log_prepare` adds it
to ImGui's atlas once the language is open and before the first frame, rasterized near the
log's text size (a 30th of the window's height) but no larger than 40 pixels, which keeps
the atlas under 2048x3300. English and the European languages keep the launcher's fonts, and
their runs build no Japanese font.

### Chinese

With the Chinese disc ([language.md](language.md#chinese)) a code from 0x8890 on means whatever that
disc's font draws at it, so no table gives its Unicode. `skies_language_unicode` gives each such code
a private-use character (U+E000 on, by its place in the font), and the log's font has the disc's own
24 by 24 glyphs at those, scaled to the text; the rest is as in Japanese. So a log kept in Chinese
reads only with the Chinese disc: in another language its characters show as missing.

The log's own words (its heading, "Nothing has been said yet", the button help) stay
English, as the launcher does.

`skies_dialogue_log_stamp` (called by `save_build_image_from_game`) writes the tag and the
file, `skies_dialogue_log_restore` (called by `save_restore_game_from_image`) reads them
back, and `title_front_state14_clear_for_new_game` empties the log for a New Game.

## Not yet

- Battle text (the battle's own captions) is not the dialog box's and is not logged.
- The log does not mark which line of a choice was picked.
- The game keeps running behind the log; a pause would need the frame to be redrawn
  without a tick.
