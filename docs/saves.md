# Saves, save anywhere and checkpoints

The game saves to slot A of a memory card through its own save menu (decision 0016),
in retail's format: a save the port writes loads in Dolphin, and one Dolphin writes
loads in the port.

## Where saves live

Slot A is a GCI folder, `<user folder>/USA/Card A`, one `.gci` file per save, named as
Dolphin names them: `8P-GEAE-SA_LEGENDS.000.gci` for the menu's file #1, up to `.006`
for #7 (`.097` for #98 with `--save-files`, below).

- By default the user folder is the per-user one SDL picks for "Skies Eternal"
  (`~/Library/Application Support/Skies Eternal` on macOS), or the folder a game launcher
  names in `RECOMPLAUNCHER_DATA` ([launchers.md](launchers.md)), or `userdata` beside the
  program in the portable download ([portable.md](portable.md)). The log names the folder:
  `[INFO: skies::card] memory card in slot A: ...`.
- `--card-dir <dir>` makes `<dir>` the user folder, so the card is `<dir>/USA/Card A`
  (made if missing). Aurora also keeps its controller-port map and imgui.ini in that
  folder. A Dolphin user folder's `GC` directory has the same layout:
  `--card-dir ~/Library/Application\ Support/Dolphin/GC` uses Dolphin's own card,
  and its `USA/Card A/*.gci` files can be copied either way.

Saves come from the user's game and stay out of git: keep checkpoint folders under
`build/` or a scratch directory.

A New Game+ ([new-game-plus.md](new-game-plus.md)) carries `NGP1`, its count and its carried
characters at image +0x2340.

With `--dialogue-log` ([dialogue-log.md](dialogue-log.md)) a save also carries, at image
+0x2360, `DLG1` and the id of its dialogue log, a file in `<user folder>/Dialogue log`;
the game never reads those bytes either.

## Save files

`--save-files` (decision 0032; the launcher's **Save files**) keeps the game's save and
Continue screens but takes the memory card out of them:

- No card question: the screens go straight to slot A's list. B on the list leaves the
  menu.
- **L and R** (or left and right) turn the list's pages: seven files a page, as the game
  lists them, fourteen pages, 98 saves. The screen opens on the page of the newest save
  (by the date the game stamps in it); with none, page 1.
- The files are the same ones in the same folder: page 1 is `SA_LEGENDS.000` to `.006`,
  the seven card mode and Dolphin list; page p holds `.(7(p-1))` on. A save on a later
  page copies to Dolphin by renaming it into a free `.000`-`.006` (inside the GCI header
  too; `--import-card` does that the other way).
- The log names each page: `[INFO: skies::save] save files: page 2 of 14`.

How it looks: the card screen's two buttons are gone. Slot A's button keeps its panel
under the Save (or Load) title but reads **Page 2/14** where "Slot A" was, without the
card icon; slot B's is not drawn. The rows past the first page show their file's own
number, `#08` to `#98`, in the game's digits: retail's `#01` to `#11` are sprite groups
3 to 13 of the menu's sprite file, each three quads ('#', tens, units) cut from one digit
sheet, so the port draws any number quad by quad from them
(`menu_sprites_draw_placed_glyph`). The help lines still speak of the Memory Card
("Collecting file information from the Memory Card"): they are the disc's text.

"Newest" is the date the game stamps in the save from the clock. Under `--fast` that
clock is virtual, starting at 2003-01-01 00:00 UTC each session, so in runs "newest"
means "saved later in its own session", not later in real time.

Card mode stays the command line's default, so recorded sessions, whose presses go
through the card question, replay as recorded; a run recorded with `--save-files` needs it
again. The launcher's **Save files** row starts on (Endymion, 2026-11-21), so a player who
starts from the launcher gets save files unless they turn it off.
`tools/routes/load-save-files.txt` is `load-save.txt` for `--save-files`: Continue, the
file the list opens on, Yes.

### The card menu's states

The save and load screens are one task (`card_menu_task`) that runs the handler of its
state from the table `lbl_802EBD30` (33 words, retail .data, read from the DOL's
disassembly). `SKIES_CARD_MENU_TRACE=1` logs each change with its frame.

| State | Handler | What it does |
|---|---|---|
| 0x00 | save_menu_state0 | first frame: pause the field (or fade in from the title) |
| 0x01 | card_menu_state_load_resources | load the menu's files, build the save image |
| 0x02 | card_menu_build_channel_screen | create the title, the slot A/B buttons (displays 3, 4) and the help window |
| 0x03 | card_menu_state_probe_cards | wait for the panels to slide in |
| 0x04 | card_menu_choose_channel | the card question: A on a slot, B (or A on none) closes |
| 0x05 | save_menu_card_probe | check the chosen card |
| 0x06 | card_menu_probe_then_scan | start the scan ("Collecting file information") |
| 0x07 | card_menu_act_on_scan | show the rows when the scan ends |
| 0x08 | card_menu_probe_until_settled | wait for the rows |
| 0x09 | card_menu_probe_then_slot_choice | **the list**: A picks a row, B goes to 0x0C, L/R turn pages with `--save-files` |
| 0x0A | card_menu_probe_when_settled | probe once the panels settle |
| 0x0B | card_menu_wait_message_until_a | a card message, until A |
| 0x0C | card_menu_move_displays_by_channel | B on the list: slide the buttons back |
| 0x0D | card_menu_close_question | close the rows and the yes/no, back to 0x04 |
| 0x0E | card_menu_open_question | open "Save to this file? Yes/No" |
| 0x0F | card_menu_confirm_save_or_load | the yes/no |
| 0x10 | card_menu_state_close_lists_then_choose | close the lists, ask for a card again |
| 0x11 | card_menu_start_load_or_write | start the read, or the write |
| 0x12 | card_menu_wait_read_and_restore | read and check the save, restore it |
| 0x13 | card_menu_return_from_slot_list | after a load: send the panels out |
| 0x14 | card_menu_wait_save_written | wait for the write |
| 0x15 | card_menu_timed_message | "Saving completed.", ten frames or A |
| 0x16 | card_menu_state_settle_then_choose | back to the list (state 8) |
| 0x17 | card_menu_slot_list | after a failed write |
| 0x18 | card_menu_open_question_handler | the format question |
| 0x19 | card_menu_format_question | its yes/no |
| 0x1A | card_menu_state_formatting | format the card |
| 0x1B | card_menu_wait_a_or_b | a message, until A or B |
| 0x1C | card_menu_start_display_moves | close: send every panel out |
| 0x1D | card_menu_state_wait_displays | wait for them |
| 0x1E | card_menu_state_fade_out | fade |
| 0x1F | card_menu_drop_backdrop_and_close | drop the backdrop and displays |
| 0x20 | card_menu_state_close | end the menu, to the field or the title |

A card-mode save, traced: 0-1-2-3-4 (A on slot A) 5-6-7-8-9 (A on a file) 0x0E-0x0F (Yes)
0x11-0x14-0x15-0x16-8-9, the list again; B 0x0C-0x0D-4, B 0x1C-0x1D-0x1E-0x1F-0x20, the
field. With `--save-files` state 4 answers slot A at once and, once the list has been up,
B: so B on the list closes the menu through the same states, and after "Saving completed."
the list stays up for another save until B. A load ends 0x11-0x12-0x13-0x1C-...-0x20.

### Bringing saves from Dolphin

`--import-card <file>` copies the Skies saves on a Dolphin memory card image (Dolphin's
`MemoryCardA.USA.raw`, or a `.gcp`) or one `.gci` into the folder as the game starts,
each into the lowest free file number, and logs where each went:

```
[INFO: skies::save] --import-card: SA_LEGENDS.001 is now file 9 (page 2)
```

It never overwrites a file and skips a save the folder already holds (the same 0x6000
bytes under any number), so leaving it set copies nothing the second time. It works in
card mode too, where only files 1 to 7 show. A Dolphin that keeps a GCI folder (its
default, `GC/USA/Card A`) needs no import: point `--import-card` at each `.gci`, or copy
them in.

#### European saves

The European game's saves (`GEAP8P`) come in the same way, from `MemoryCardA.EUR.raw`, a
`.gci`, or the folder `GC/EUR/Card A`. A `.gci` must go through `--import-card` rather than be
copied in, because the card finds a save by its game code: the import writes `GEAE` in the
`.gci` header and leaves the 0x6000 bytes of the save alone.

Nothing else differs, checked on the two discs (2026-12-28):

- The functions that build, sign, write and scan a save are the US ones instruction for
  instruction (0x801A456C, 0x801A41EC, 0x801A3B30 and 0x801A2D60; addresses aside), with the
  same signature. `memory_card_find_skies_save` differs in the game code. The one that restores
  a save (0x801A4354) differs in where it takes the ship's name from, a language's string table.
- The saved blocks sit at the same distances from each other, so they have the same sizes.
- All 258 field scripts name the same event flags and the same script bytes in both games, but
  for byte 87, the European game's language. It is saved; no US script names it, and with a
  European language the port writes it every frame, as the European game does.
- The names in a save are written again from the running game's tables as it loads.

Tested 2026-12-28 with a save the European game wrote in Dolphin (the Lower City inn). Imported
from the `.gci`, it loaded in the same room with the same party, levels, gold and play time, on
the US disc; it also loaded on the European one in French. From a raw card image it was listed
and loaded in the same room. A second import copied nothing.

The Japanese game's saves have another name and are not read.

`tools/saves/card_image.py out.raw a.gci b.gci ...` builds a 59-block card image from
`.gci` files, for testing the import. Tested 2026-11-20: a real Dolphin card image with
seven Skies saves went into the free numbers, the three the folder already held skipped,
the last onto page 2; a built image likewise; a second run copied nothing.

## Automatic saves

`--auto-save` (decision [0063](decisions/0063-automatic-saves.md); the launcher's **Automatic
saves**, on from the start) saves by itself every few minutes, twice at the same moment:

- **A save state** in one of three slots of their own, the column "Automatic" on the screen of slots
  ([save-states.md](save-states.md)).
- **A save** in one of three files of their own, `SA_LEGENDS.098` to `.100`, which outlives an
  update. Continue lists them on a page called **Automatic**, between page 14 and page 1, and opens
  on it when the newest save is one of them. The page isn't there when saving, or when there are
  none. Needs `--save-files`.

Each new one takes the place of the oldest of its three. The player's slots and files are never
touched. "Autosaved" shows in the corner for a second, and the log has a line:

```
[INFO: skies::save] frame 9120: automatic save on route 101, a save, a state asked for
```

It saves where the save menu could be opened with `--save-anywhere`, as the controls come back after
a battle, a menu, a talk or a new scene, or when nothing has been touched for two seconds: 3 minutes
after the last one in a new place, 5 in the same place (game time, so fast-forward brings them
sooner), and never twice without a press in between, so a game left alone keeps the three it has.
Turning the camera with the mouse counts as touching something, as a stick does. The player's own
save starts the wait again, and so does loading. `auto_save_when.h` has the rule, and
`tests/host/auto_save_tests.c` plays it through.

The save is the one the menu would write there: the same image (`save_build_image_from_game`), date,
play time, banner and icon. So it loads as a save made with `--save-anywhere` does: at the place's
own load spot, or with `--load-where-saved` on the spot itself. Its date, like any save's, is the
player's clock's also after a save state from an earlier day was loaded, though the game's clock
goes on from the state's moment then (`skies_os_get_date_time`): Continue opens on the newest save
by it. The list shows its place by the name the save states use for the scene, because the game's
own name is whatever save point was touched last. With `--dialogue-log` it carries its log, and
takes the log of the one it replaces away with it.

Tested on the Mac, 2026-12-29: saves every 5 to 10 seconds on a walk in Pirate Isle and on the world
map left the player's own files byte for byte as they were, and the random numbers and positions as
without them; the saves loaded where they were made, from Continue's Automatic page, and the states
carried on. Each one makes a single frame late, by 8 to 10 ms on a 33 ms frame (15 to 21 on an Odin
2; [save-states.md](save-states.md#the-time-it-takes)); the file is written on a thread of its own.

It does nothing while a `--replay-pad` file plays or a cutscene is shown from the launcher. For
tests, `SKIES_AUTO_SAVE=<seconds>,<seconds>` sets the two waits and lets it run in a replay;
`SKIES_STATE_FOLDER` ([save-states.md](save-states.md#tests)) keeps its states out of the player's
folder, as `--card-dir` does its saves.

## Save anywhere

`--save-anywhere` lets L + R + Z on controller 1 open the save menu wherever the player
could open the field menu: free control in the field or on the world map, no event,
menu, battle, fade or transition (decision 0017). A press that is not allowed is logged
once with the reason:

```
[INFO: skies::save] frame 25771: L+R+Z: opening the save menu on route 101
[INFO: skies::save] frame 28500: L+R+Z ignored: not in the field or on the world map
```

The menu is the game's: pick the card, the file, Yes; "Saving completed"; B twice goes
back to the field. A save records what a save point's records, the player's position
included. After a load, though, the scene's script decides where he stands: a scene's
load branch puts him at a spot of its own, most often its save point. Alfonso's ship
(route 101) always puts him in its save room, in Dolphin too. On the world map the load
branch reads the saved pose back, so the ship comes back where it was saved and facing
the same way. `--load-where-saved` (next section) puts him back on the spot in the field.
On Sailors' Island (route 4a) the load spot is inside the inn: after a save made outdoors,
walking out stops at the doorstep until the player presses A at the door once
(the development notes).

### Rooms without a save point

Most scenes have a branch for a load, or one for anybody. Some rooms retail never saves in have
neither: map 33a's start script asks for the scenes one can come from (the world map, 33b and
so on) and nothing else, so a save made there with `--save-anywhere` loaded into a black screen
for good, with nobody placed and no camera (found by the bot, 2026-12-26). The port now enters
such a scene again as if from one it asks for, a neighbour on the same route first, which is
the game's own way in (`src/features/saves/unplaced_load.c`); with `--load-where-saved` the
party then stands where it saved. After three that place nobody the party is put on the saved
spot. Always on: it acts only when the script has no branch for a load, nobody has been placed, and
the player stands on no floor 150 ticks after he has control. Four rooms were broken that way of
those tried: 20b, 28b, 33a and 115c. The log says so:

```
[INFO: skies::save] frame 2290: the loaded scene 33a has no way to load; entering it as from 33b
```

## Load where saved

`--load-where-saved` (decision 0033; the launcher's **Load where you saved**, off by
default) puts the player back where he saved when a save loads: the map, the spot, the
way he faced, the camera, and the scene's colour, lights and ship map as they were. The
scene's own load still runs (objects, music, story flags); only what it sets for its save
point is swapped. The log says what it did:

```
[INFO: skies::save] load where saved: route 101b at (126.9, -48.0, 97.2), ground saved, camera and colour saved
[INFO: skies::save] load where saved: placed on the saved spot (ground 7) instead of the scene's
[INFO: skies::save] load where saved: the camera as saved (kind 3) instead of the scene's
```

A save made with the option on records, besides the pose retail records, the ground the
player stood on (the mesh his ground probe is on, which picks the light area and the
objects drawn) and the camera, colour, lights and ship map, in image bytes retail never
writes or reads (+0x1700 and +0x1720 on; decision 0033). A follow camera (the kind that
turns behind the player as he walks, as on Crescent Isle) is saved at the angle it has,
not the one its scene first gave it. A camera that trails him (Nasrad's market) is saved
where it trailed. A scene with no load branch of its own walks him in from its door as
anyone arriving; that walk-in is left out, so he keeps the spot and the way he faced. The
file stays a retail save: retail, Dolphin and the port without the option load it as an
ordinary save.

A save made without the option (retail's, Dolphin's, older saves) still loads on its
spot: the ground is the floor found under the saved pose. The camera, colour and lights
are then the scene's, which are right near the save point and may not be elsewhere (the
balcony of Alfonso's ship would load with the save room's red alert).

Where it keeps the scene's spot, and says so in the log:

- **No floor under the saved pose** by the time the scene fades in (a pose of (0, 0, 0)
  from a scene where the player is a ship, such as the rift crossing on route 122a). A
  floor the scene loads after placing the player (the Lower City inn basement, route 5b)
  counts: he is placed on the ground the scene names, and the floor is checked each frame
  until it loads, then he is seated on it.
- **The world map**: retail already puts the ship back.
- **A scene that places no one** before its fade-in, unless it is entered again as above.

Saves can only be made where save anywhere allows (decision 0017): never during an event.
`SKIES_LOAD_TRACE=all` logs the ground, light area, colour, light tracks, ship map, pose
and camera whenever one changes; `=1` every frame for 600 frames after a load.

## Faster card screens

Retail's save menu runs its card work one step a frame: the slot scan behind
"Collecting file information" takes a step for each empty slot and three for each slot
with a save, and the save itself about nine. A card's latency kept each step busy on the
console. The port's card calls complete at once, so the scan's per-slot steps
(fn_801A2D60) and the save's steps (fn_801A3B30) run back to back in one frame. The
card sees the same calls in the same order, and the file written is the same: on the
`opening-antonio-save.txt` route it differs from the one-step-a-frame build only in the
GCI directory entry's time stamp. What remains of each bar is the panel's slide in and
out, about 18 frames for the scan and 12 for the save.

The menu draws random numbers while it waits, so a shorter scan changes the random
state after it. For a run compared with Dolphin frame for frame, `--retail-card-pacing`
keeps retail's one step a frame.

## Checkpoints for runs

A checkpoint is a card folder with one save in it. Make it once, then start runs from it.

1. Save: run the route to the point, press L+R+Z and drive the menu.
   `tools/routes/opening-antonio-save.txt` does this on Alfonso's ship, at the foot of the
   ladder from the balcony:

   ```
   tools/run/run.py --name balcony -- --disc <image> --fast --save-anywhere \
       --card-dir build/saves/balcony --frames 26700 \
       --press "$(cat tools/routes/opening-antonio-save.txt)"
   ```

   It writes `build/saves/balcony/USA/Card A/8P-GEAE-SA_LEGENDS.000.gci` (about 2.5
   minutes in a release build). Under `--fast` the route is deterministic: a release
   and an ASan run wrote the same bytes.
2. Load: start a run on the same folder with `tools/routes/load-save.txt`: Continue, slot
   A, the file the list opens on (with one save on the card, that one), Yes. The scene has
   control from about frame 2200, so a route that goes on from the checkpoint presses from
   there:

   ```
   tools/run/run.py --name from-balcony -- --disc <image> --fast \
       --card-dir build/saves/balcony --frames 4000 \
       --press "$(cat tools/routes/load-save.txt),2300:UP:60,..."
   ```

   Copy the folder first if the run may save again. The checkpoint's frame numbers start
   from the title screen, not from the original route.
3. A checkpoint from Dolphin works the same way: copy the `.gci` from Dolphin's
   `GC/USA/Card A` into `<dir>/USA/Card A`. In Dolphin, a save can be made anywhere by the
   same request the port makes: with the player free, write `oracle.py write 803473B0
   00000000` and `oracle.py write 803473B4 00000001` (on the world map, `803473B0
   00000001`); the game's save menu opens.

The battle seeds come from the OS tick at each scene load and battle, so a run from a
checkpoint and one through the whole route can meet different random battles after it.

## The file

`SA_LEGENDS.00n` is 0x6000 bytes: the comment (the game's name and the file's line), the
banner and icon (copied from the disc's `ea_mc_banner.tpl` and `ea_mc_icon.tpl`), and at
+0x1440 the 0x3200-byte image of the game's state, big-endian as on the console, with a
XOR checksum. `src/formats/save_data.c` lists its layout and converts it at the card;
decision 0016 has the evidence. The last-save date in the image comes from the OS clock,
which under `--fast` is virtual (it starts in 2002).
