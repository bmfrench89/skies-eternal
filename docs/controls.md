# Controls

The game reads four GameCube pads; the port gives controller 1 a controller through SDL and
the keyboard at once. Both are aurora's: it keeps one key for each GameCube button and each
way of the two sticks (`keyboard_bindings.dat` in the user folder), and for each controller
one native button for each GameCube button (a `.controller` file named for it, beside it).
`src/features/controls` names those for the player, offers keyboard layouts, and changes
one at a time; the launcher's Controls section ([launcher.md](launcher.md#controls)) is
where the player does it.

## What players hit before (2026-12-20)

A player's feedback (2026-12-18, at the Green Gigas) listed the keybinds as one of three
things that bothered them. Reading the code:

- **Nothing could be changed.** Aurora loads and saves `keyboard_bindings.dat`, but the port
  had no screen to change it: a player who wanted other keys had to write a binary file. The
  same held for a controller's buttons.
- **The default is an emulator's.** With nothing saved, controller 1 got Dolphin's default
  keyboard layout: arrows for the stick, X and Z to confirm and cancel, T/F/G/H for the D-pad.
  Fine for someone coming from Dolphin, odd for anyone else, and written down only in part (the
  README listed the face buttons and the stick).
- **The port's own keys didn't always step aside.** Tab (fast-forward) and Backspace (the
  dialogue log) were read unless a GameCube *button* had them, but not when a stick direction
  did; P opened photo mode whatever the keys were.

## The layouts

| Control | Dolphin's (default) | WASD |
| --- | --- | --- |
| A (confirm, talk) | X | Space |
| B (cancel) | Z | Escape |
| X (the menu) | C | F |
| Y | S | R |
| Z | D | C |
| Start | Enter | Enter |
| L, R (turn the camera; a key presses the button and the analog trigger fully) | Q, W | Q, E |
| Stick | arrows | W, A, S, D |
| D-pad | T, G, F, H | arrows |
| C-stick | I, K, J, L | I, K, J, L |

A key pushes its stick all the way; the game clamps it to the GameCube's 72, a run. The
WASD layout keeps clear of the port's own keys (below), and its combinations still reach:
L + R + Start (the cheats menu) is Q + E + Enter, L + R + Z (save anywhere) Q + E + C,
L + R + Y (photo mode) Q + E + R.

A player with no saved keys gets the default (`skies_controls_default_layout`); a player who
changed any key keeps theirs, since `keyboard_bindings.dat` records that they were set.

## Changing one

`skies_controls_set_key(control, scancode)` puts the key on the control; a control that had
the key gets the one this control had, so no key is ever on two controls (two would press
both: the PAD adapter maps each key to every GameCube control it is listed for).
`skies_controls_set_button` does the same with a controller's native buttons. Only the face
buttons, Z, Start and the D-pad take a controller button here; the sticks and the analog
triggers stay on the controller's sticks and triggers. **Put its buttons back** restores the
controller type's default (`PADRestoreDefaultMapping`: the GameCube pad's buttons by position,
so on an Xbox pad A is A and B is B, and on a Switch Pro Controller the bottom button is A).

Every change is saved at once (`PADSerializeMappings`), and the game reads the same bindings
when it starts. `PADSerializeMappings` writes the keys and every controller's buttons together,
so changing only a controller's button also saves the keys as they are: from then on that
player counts as having chosen their keys, and a later change of the default layout passes
them by. Tested on the Mac with a DualSense (2026-12-20): the column names its buttons, a swap
is written to its `.controller` file and kept over a restart, and Put its buttons back restores
the defaults.

In the launcher a row listens for six seconds; a click elsewhere stops it. While it listens,
and until the key or button that answered is let go, the keyboard and the controller don't
move round the launcher, and Escape doesn't quit (it can be bound: WASD's B is Escape). A
controller's row waits for the button that chose it to be let go before it takes one.

## The port's own keys

| Key | What | Controller |
| --- | --- | --- |
| Tab | fast-forward while held (Gameplay: Fast-forward while held) | left shoulder |
| ` (backtick) | battle speed on or off, in a battle (Gameplay: Battle speed) | right stick's click |
| Backspace | the dialogue log | Back |
| F7 | pause or resume [Auto-advance dialogue](auto-dialogue.md) during dialogue | left stick's click |
| P | photo mode | L + R + Y |
| F5, F8 | save and load the quick save state ([save-states.md](save-states.md)) | |
| F6 | the save states' slots | L + R + X |
| F12 | save a screenshot | |
| F11 | full screen or a window | |

Tab, the backtick, Backspace, P, F5, F6, F7 and F8 step aside when the player puts a GameCube control on them
(`skies_controls_key_bound`, which counts the stick directions as well as the buttons); the
controller buttons step aside when the controller's mapping uses them
([fast-forward.md](fast-forward.md#buttons), [dialogue-log.md](dialogue-log.md)).

## Battle buttons

`--battle-buttons` (the launcher's Gameplay: **A button for every battle command**; off by
default) gives every command of a battle, on foot or between ships, a button of its own, as
Persona 5 does, so nothing has to be scrolled to (Endymion's idea, 2026-12-22). Each gear of the command wheel
shows its button, with its name beside it, so every choice can be read at once (Endymion chose
this over a layout without the wheel, 2026-12-22).

| Button (GameCube; Xbox pad) | In the console's scheme | With battle buttons |
| --- | --- | --- |
| A (A) | choose what the wheel shows | the same: Attack, as the wheel opens |
| B (B) | back to the member before | Guard |
| X (X) | the status window | Items |
| Y (Y) | the weapon's colour | Magic |
| Z (RB) | | S-Move |
| D-pad up, down | turn the wheel | Focus, Run (or Vyse's special commands in its place) |
| D-pad left, right | turn the wheel | back to the member before, the weapon's colour |
| Start (Menu) | | the status window |
| Stick | turn the wheel | the same |

Only the wheel itself changes: the spell, S-move, item and target menus it opens take the
buttons they always did.

A ship battle's wheel has the same, with the ship's commands, and so does the turn's grid, where
a command is given the round it happens in:

| Button (GameCube; Xbox pad) | On the ship's wheel | On the grid |
| --- | --- | --- |
| A (A) | choose what the wheel shows: Attack, as it opens | place it where the cursor is |
| B (B) | Guard | back |
| X, Y (X, Y) | Items, Magic | |
| Z (RB) | the special cannon | |
| D-pad left | back to the member before | place it in round 1 |
| D-pad down | Run | round 2 |
| D-pad up | Focus | round 3 (nothing, in a party of three) |
| D-pad right | the crew's commands | round 4, the last (3, in a party of three) |
| Stick | turn the wheel | move the cursor |

- **The rounds go left, down, up, right**, as DDR lays its arrows out, so the last round is always
  right (Endymion, 2026-12-23); a party of three has three rounds, left, down, right. A cannon that
  fires over several rounds, or whose shot lands later, asks twice as it always did, and the second
  press is its last round: left, left for round 1 alone, left, up for 1 to 3. The next turn's
  rounds have the same buttons, each going to the first round that can use it, and a party of
  three has up spare for the fourth round of a cannon that reaches it.
- **Each open round shows its button** in the member's row; a round that's taken shows none, and
  its button buzzes.
- **A gear that isn't on the wheel yet** (the special cannon, the crew's commands) has no button.
  The special cannon's buzzes while no round can take it, and gives the game's own reason when
  only the spirit is short.
- **The ship's panel is 26 pixels higher**, for the names of the wheel's top gears to fit under it.

- **Nothing on L and R.** L + R + Start, + Z, + Y and the camera are theirs, so while either is
  held the wheel ignores the rest.
- **A B too many isn't Guard.** B backs out of a menu, so for ten frames after a B has
  brought the wheel back, B does nothing.
- **The D-pad and the stick are told apart** by reading controller 1 as PADRead returns it:
  the game's pad records fold the stick into the D-pad's bits (`controller_update_directions`).
- **The pictures** are the labels on what was pressed last: the controller's own (A, Cross, RB,
  R1) wherever the player has put each control, the keyboard's keys, or the GameCube's names
  while the touch controls show. A command that can't be chosen has a faint one.
  `SKIES_BATTLE_BUTTONS=keyboard` or `gamecube` picks a set for a scripted run; `xbox`,
  `playstation` or `switch` draws the connected controller as that one.
- **The names** are each language's own, read off its disc's wheel, where they are pictures, and
  written out in `kWords` (Japanese reads the English). Run's becomes Crew Sp. when Vyse's Blue Rogues and Prophecy take its place.
- **Live battles** open the same wheel, so it takes the same buttons; the D-pad's left closes it.
- The autopilot's `turn`, `cast` and `guard` press the console's scheme (LEFT turns the wheel):
  run them without the option.

`src/features/controls/battle_buttons.c` reads the buttons (`tests/host/battle_buttons_tests.c`),
`battle_buttons_draw.cpp` draws them. In a ship battle, `ship_command_list_cursor_step` asks for
the command and `skies_ship_round_button` (`src/game/shipbattle/ship_turns.c`) places it in its
round, for each of the grid's five pickers.

## The battle bar

`--battle-bar` (the launcher's "Mouse and touch battles", off by default) gives battles a
layout made for a mouse or a finger, in place of the wheel and its lists. On foot:

- **The commands are tiles along the bottom**, each with its gear and name, beside everyone's HP
  and MP. Keys 1 to 7 pick them.
- **The whole field stays in view** above the bar while the party chooses: the camera stands behind
  the party and to one side, as near as has everyone in the picture (`frame_field`). The
  console's own cameras run on underneath, so what waits for them and the random chain are as ever.
- **Clicking an enemy attacks it**, with nothing else chosen. The Attack tile does the same in two
  steps and shows the game's own box for the enemy pointed at.
- **Magic, S-Move and Items open one list** above the tile, all of it: no pages, no turning
  through the colours. It scrolls with the wheel or by dragging. The choice is then clicked onto a
  fighter or, for the party, onto their box.
- **Back** is a tile at the left, the right button, or Esc: out of a list, or to the member before.
- **Weapon** changes the weapon's colour.
- **A dot on each portrait** is the colour of that member's weapon.

Between ships:

- **Each gun has a card**, with its kind, name and Spirit cost, and the other commands tiles under
  them. Keys 1 to 4 are the guns, 5 to 0 the tiles; Run has none.
- **The turn grid is the game's own**, and a round is picked by clicking its column, by its number, or
  by dragging the gun (or Guard, Focus or the special cannon) onto it. The rounds the command can
  have are outlined, and what it costs and does is written under the grid.
- **A gun that runs on, or lands later, asks for its last round** the same way.
- **Items, Magic and Crew open one list**, the ship's items before the bag's.
- **The game's messages** (no round left, not enough Spirit) come up in the bar's place until a click.
  The special cannon's tile only buzzes in a turn with no round for it, as on the wheel.

At the sides, on foot (`--battle-bar-place`, the launcher's "Mouse and touch battles' layout"):

- **The party is down the left and the commands down the right**, by the thumbs, with no bar under the
  fight. An open list takes the commands' place until something is picked or Back is.
- **`auto`, the default, does it for a finger** on a picture as wide as a phone's (18:9 and up); the mouse there, and
  narrower screens, keep the bar along the bottom. `sides` does it from 16:9 up whatever is used, `bottom` never.
- **The camera frames the fighters between the columns** and down to the picture's foot (`place_bar`,
  `frame_from`). A side with a camera's hole or round corner has its column that much further in
  (`skies_bar_safe_sides`).
- **Ship battles keep the bar**: the game's own panels are at the sides there.

In both:

- **A command being dragged** to its round or its target has its picture along, on the pointer or just
  over the finger.
- **A message or the results screens** go on with a click, which is A while no menu is up.
- **By touch** the lists' rows are taller. On the turn grid a finger slides to the round it wants, whose
  column lights, and picks it by lifting. The touch controls' pad stays away while a turn plays too;
  a touch then brings it back.
- **Nothing needs hovering or a right button**, so a finger can do it all: tiles are at least 44 of
  the screen's 480 lines, a near miss of an enemy counts, and a choice that would go off with no
  target takes a second tap, the first showing what it does. The touch controls hide while the bar is up.
- **A controller brings the wheel back**, and so does a key that stands for one of its controls;
  the press that does it is kept from the menus. Moving the mouse, clicking or touching brings the bar.
- **The game decides everything.** The wheel, lists and target cursors still run, undrawn, and a
  click reaches them as presses of controller 1, one at a time, each waiting for the menu to answer
  (`walk`). `--record-pad` keeps those presses, so a recording replays without the bar.
- **Where it stays away:** live battles, Japanese (its font has no kana), and while a
  script or a replay has the pad.
- `SKIES_BATTLE_BAR="tile:1;row:0;slot:4"` taps through a battle with nobody at the mouse
  (`script`, battle_bar.c), taking over from the `--press` or `--replay-pad` that got there.

`src/features/controls/battle_bar.c` works it (`tests/host/battle_bar_tests.c`), `ship_bar.c` between
ships (`tests/host/ship_bar_tests.c`),
`battle_bar_events.c` reads the window's events. The battle's wheel task draws the bar where it would
draw the wheel (`battle_bar_draw`, `src/game/battle/party_hud.c`; `ship_bar_draw`,
`src/game/shipbattle/command_wheel.c`): the pieces, the game's own portraits and gears, then the words
(`battle_bar_draw.cpp`).

### The battle bar's look

`--battle-bar-theme` (the launcher's "Mouse and touch battles' look") picks what the bar is made of:
`brass` (the default), `chart`, `moonlit` or `plain`, which has no art. Themes change nothing but the
look: a click lands in the same place in all of them.

- **The words are in the game's own font**, taken from the disc's font file when a battle first shows the
  bar (`bar_canvas.cpp`). The console draws every letter in a cell of one width; here each is closed up to its
  own, and the 24-line letters are made three times as fine so they stay sharp in a big picture.
- **A theme is a row of a table** (`battle_bar_theme.cpp`): the colours of the words on each ground, and its
  pieces from `assets/battle-bar/<theme>` (`battle_bar_theme.h` lists them: the bar's ground, cards, panels,
  tiles, a key's cap, the marks round a target). Frames keep their corners' size and stretch between them, and what a
  theme has no piece for is drawn in plain colours. A new `.png` there is compiled in by itself, and the table names it.
- **The commands' and guns' pictures** (`assets/battle-bar/icons`) are the same in every theme with art, in place of the
  game's gears; `plain` keeps the gears.

## The mouse

`src/features/controls/mouse.c` is the port's one place that holds the mouse for the game: a
feature asks for the pointer each tick (`skies_mouse_hold`), takes the motion since it last
asked (`skies_mouse_take`), and lets go when it is done. Losing the window, the port's own
pages that stop the game (the options, the save states' slots) and photo mode let it go too. It knows nothing
about what the motion means, so a feature that wants the mouse for something else starts here.
`skies_mouse_peek` reads the motion without taking it, for pictures between ticks. Its one user
today is the camera on foot and behind the ship
([camera-control.md](camera-control.md#the-mouse)). The left and right
buttons, where the pointer was, and the wheel are read for a click (below); in a battle the battle bar reads
them itself, with the pointer free.

### A click

`--click-to-interact` (the launcher's Click to interact; off by default) is the option for it: the pointer stays on
the screen, outdoors and at sea too, and the **right button held** turns the camera as the mouse camera does
(`mouse_camera.c`'s `hand_turns`), at `--mouse-sensitivity`. Endymion asked for that after trying the clicks with the mouse
camera, whose pointer is hidden wherever the camera follows (2026-12-30). With both options on, the button has to be held.

With it, the mouse camera or the battle bar on, a left click does what A does (`src/features/controls/mouse_click.c`,
2026-12-30): on foot and on the ship it talks, opens, uses a door or lands; in a conversation, and
at a discovery's card, it moves things on. It is held as long as the mouse's button is.

- **At a choice it picks the line it was made on**, not the one that is lit: the D-pad's presses to
  that line, then A. A click above or below the lines does nothing (how far left or right it is doesn't matter), and a button of the player's own calls
  the presses off.
- **It does nothing on the world map's panel and in the cheats menu.** A click there would take the lit
  line, wherever the pointer was.
- **Battles aren't its business**, on foot or between ships: they are the battle bar's, up to the last results
  screen. The messages on the map after one are the click's.
- It becomes presses of controller 1 at the game's own reads, so the game decides everything and
  `--record-pad` keeps them; a replay or a `--press` script has the pad to itself.
- A click made while one of the port's pages stopped the game (photo mode, the save states' slots)
  is forgotten when the game goes on (`skies_mouse_forget_click`).
- `SKIES_CLICKS="900:300,1200:330:480,1300:r,1400:w-2"` clicks with nobody at the mouse, for tests and
  recordings, as the window's own events: at presented frame 900 on line 300 of the window's height as 480
  (bars included), in the middle; at 1200 on line 330, 480 across its width as 640; at 1300 a right click; at
  1400 the wheel two notches down. It clicks during a `--press` script or a replay too.
  `SKIES_DRAGS="900-1000:r:300:320:240:400"` holds the right button (`l`, the left one) over those frames while the
  pointer goes from line 300, 320 across to line 240, 400 across.

**In the game's menus** (`src/features/controls/menu_click.c`, 2026-12-30) the field menu, the shops, the save
menu and the title's lines take the mouse too:

- **A left click picks what it is on:** a line, a tab, or the arrow that turns a page or goes to the next
  member. The cursor is walked there with the D-pad and then A is pressed, so a click acts at once, as A on the
  line does. A click on nothing does nothing.
- With `--save-files`, the left half of the save menu's "Page 1/14" turns back a page and the right half turns on.
- **A right click goes back**, as B does.
- **The wheel** moves the cursor a line a notch. Where a shop asks how many, it changes the number, and a click
  on the lit line or on the price agrees to it. Another line does nothing there, since A would buy the lit one,
  and nor does a double click's second.
- What is where comes from the menus' own records (`src/game/menus/menu_points.c`): the windows slide and the
  lists turn pages, so nothing is a fixed place but the rows inside a window. With `--widescreen` a menu drawn
  against an edge is looked for there.
- A button of the player's own calls the way to a line off, and so does another click.

## Touch controls

On a touch screen the game can draw a GameCube pad over itself
(`src/features/controls/touch_controls.cpp`, 2026-12-20). Players on phones and tablets asked
for it: until then touch worked only in the launcher.

| Part | Where | What it does |
| --- | --- | --- |
| Stick | lower left | A finger anywhere on the left half below the top row (off the buttons and the D-pad) takes it; the ring jumps under the finger unless it landed on the ring, and goes home when the finger lifts. Its edge is a full push (127, which the game clamps to its run, 72); less walks. |
| C-stick | lower right, left of B | The same on the right half, with a yellow knob: on foot it turns the camera (and, with Camera control, tilts it), on the ship it climbs and dives, and in battle it moves the camera ([camera-control.md](camera-control.md)). |
| D-pad | right of the stick | Eight directions, rolling under a finger that started on it. |
| A, B, X, Y | lower right | The GameCube's arrangement (a big green A, a red B below and left of it, X to its right, Y above it), or with `--touch-style diamond` a diamond like most pads': A at the bottom, B left, X right, Y on top, by position as the port maps an Xbox, PlayStation or Switch pad. A finger slides from one to the next without lifting. |
| L, R | the top corners | The button and its analog trigger, as a key presses them (180). |
| Z | on the top row, beside R | |
| Start | bottom middle | |
| >> | under L | Fast-forward while held; only with Fast-forward while held on (`--fast-forward`). |
| Auto | the top middle | Pauses and resumes [Auto-advance dialogue](auto-dialogue.md); only with it on, while a message is up. Not in the arrangement the player edits. |

Combinations work with several fingers: L + R + Start opens the cheats menu, L + R + Z saves
anywhere, L + R + Y opens photo mode, L + R + X the save states' slots.

**Moving them.** On Android the launcher's Controls section has **Arrange...**, which fills the
screen with the pad: drag any control where your thumbs want it, tap one to make it smaller or
bigger (60 to 180%) or to hide it, and **Put them all back** restores the style's arrangement. The
toolbar steps aside while a control is dragged, and moves up or down when a control is left in the
middle, so none is trapped under it. Android's back works as Done.
**Done** writes `touch_layout.txt` in the port's folder, which the game reads as it starts
(`src/features/controls/touch_layout.cpp`). Each line is one control a player moved,
`<style>.<control> = x y left|right|middle top|bottom scale [hidden]`, in hundredths of the
screen's height from the edges nearest it, so a layout made on one screen shape sits the same
way on another; each style keeps its own. A control dropped within 3 units of the middle
counts from the middle (Start). The editor is drawn by the same code as the game's pad, so
`tools/launcher/preview.py` shows it (`touch-edit=gamecube|diamond`, `touch-select=N`).

**When it shows.** `--touch-controls auto`, Android's default (the launcher's "When there's no
controller"), shows the pad when the game starts with no controller connected and hides it the
moment a controller's button or stick, or a key, is used; the next touch brings it back, and
that touch only shows it, so nothing is pressed blind. Android's back gesture and the volume
keys don't hide it. `on` always shows it; `off`, the desktop's default, never does.
`--touch-size small|medium|large` and `--touch-opacity <percent>` change how it looks; the
launcher's Controls section has all three on Android.

**How it reaches the game.** vi.c hands every window event to `skies_touch_event` from aurora's
event poll, on the game thread. PADRead (`src/sdk/pad.c`) adds what the fingers hold to
controller 1 first, before `--press`, `--replay-pad` and the overlays that take the pad, so a
`--record-pad` recording of a touch session replays the same with a controller, and the cheats
menu, the dialogue log and the rest read touches as the controller's buttons. While the pad shows,
controller 1 reads as connected. A button tapped and let go between two of the game's reads (30
a second) is still read once: each press is latched until the next read.

Only a touch screen counts (SDL's direct touch devices); a Mac's trackpad also reports fingers.
`SKIES_TOUCH_MOUSE=1` lets the left mouse button stand in for one finger, to try the pad on a
desktop with `--touch-controls on`.

The letters are drawn with the launcher's Fredoka, added to ImGui's font atlas at 64 pixels as
the game starts (`skies_touch_prepare`), since ImGui's own font is a small bitmap.

Photo mode reads the controller itself while it holds (aurora's PADRead), so it adds the touch
controls to it and draws them; Android's back closes it too. Before that, a touch-only player who
opened it with L + R + Y could not close it (Odin 3 Portal, 2026-12-20). In the editor, back
(Escape, a controller's B) is Done, and a faint box marks where the widescreen minimap sits.

Not yet: there is no Back for the dialogue log; the editor is only in the launcher, not in the
game.

## Not yet

- One key for each control: no second key (Enter and Space both confirming). Aurora's
  action bindings (`aurora::pad::set_action_bindings`) could add them.
- Changing keys during play: the Controls section is in the launcher (hold Shift as the game
  starts, or turn on "Open this launcher every time").
- The port's own keys can't be moved.
