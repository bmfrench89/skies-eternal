# The second screen (dual-screen handhelds)

On a handheld with a second display, such as the AYN Thor, the bottom screen can be the captain's
logbook while you play on the top one: the chart, the party, what you carry, the journey so far,
and in a battle both sides of it.

![Both screens in flight: the ship on top, and below it the world chart with a course set](images/companion-sky.jpg)

*The pictures on this page are screenshots from an AYN Thor. Some of the chart, the crew and the
discoveries was filled in for them, so a new game shows less.*

## Turning it on

It is off by default. In the launcher, open **Graphics**, scroll to **Second screen**, switch it on
and set sail. On the command line it's `--companion`. It's there on Android only.

It uses only a second screen that is built into the handheld. A television, a monitor or an add-on
screen that you plug in shows the game, as it does without this option. With no built-in second
screen it does nothing.

![The launcher's Graphics page with Second screen switched on](images/companion-launcher.jpg)

Until a game is loaded, and after a game over, the bottom screen shows the logbook's cover.

## The pages

Tabs along the bottom turn them. The first tab follows the game.

**The first tab: where you are**

- **On foot** in a town or a dungeon that has a map (the small one at the bottom right of the
  game's screen): the same map, large, beside the party. It fills in as you explore, as the game's
  does. An arrow shows where you are and which way you face, and a red cross the destination the
  game marks, when it marks one. The game's own Z button still hides the small map on the top
  screen, so you can keep the map on the bottom one only.

  ![On foot: the same map large on the bottom screen, beside the party](images/companion-map.jpg)

- **On foot in a mod's room without a map:** what the mod says of it: the room's name, and things
  to do, each with a ring that is ticked once it is done. They are `note:` lines of the mod's
  `mod.txt` ([modding/disc-mods.md](modding/disc-mods.md)).
- **Elsewhere on foot:** the world chart. Where there is a map or notes as well, the button under
  the party turns between the two.
- **In the skies:** the world chart, with your ship on it, the way it heads and the wake behind it.
  The regions are coloured and named as the save screen names them. What the game's own map has not
  uncovered yet lies under cloud, and only the places that the game's map would mark are marked.
  Beside it are a compass and the altitude, 1 to 10.
- **A course:** tap a place, or any part of the chart. The chart shows the line to it, the compass
  the way, and the card its name, the direction, and how long it takes at the speed you have flown.
  It is a mark for your eyes: the ship is not steered.
- **In a battle:** the round, the crew's Spirit, and a card for each foe: its face, its name in the
  game's own lettering, what holds it (poison, sleep and so on), its HP, and how it takes the six
  Moon Stones. A bright stone with a factor ("x1.5") is a weakness, a struck one ("x.5", "0") a
  resistance, a pale one is normal damage. The factor is what the game's damage code multiplies by.
  Below stand the party's HP and MP, what holds each member, and the stone each weapon is set to.
  The page stays up while the game asks whether to try a lost battle again.

  ![A battle: each foe's HP and how it takes the Moon Stones, with the party below](images/companion-battle.jpg)

- **In a ship battle:** Spirit and both ships' HP, the numbers the game's own screen shows.

**The other tabs**

![The party, the items, the journal and the settings](images/companion-pages.jpg)

**Party:** each member's level, HP and MP, what is missing to the next level, what they wear, and
their stats.

**Items:** the inventory in its eight kinds. Tap one to read what the game's menu says of it. A red
mark is on what is worn or fitted, which counts among what you have.

**Journal:** Vyse's title, the time played, the gold, the foes beaten, the discoveries and the Chams
so far, and the crew by name. Only those who have joined are named.

**The wheel:** the settings of these pages: dark paper for the night, the foes' HP and their
weaknesses (for those who would rather not know), whether a battle turns to its own page and back,
whether the page dims during scenes, and a light buzz on touch. They are kept on the device.

**The quick buttons**, at the right of the tabs on every page:

- **Fast:** fast-forward until pressed again, at `--fast-forward`'s speed (2x without it).
- **Save:** opens the save menu wherever save anywhere would. Needs save anywhere on, and lights
  only when a save can be asked for. On the world map it goes through the ship's own panel, so it
  stays dark where the story keeps Save off that panel.
- **Fights:** random battles on or off, as the cheats menu's toggles.

During a cutscene, a dialogue or a menu, everything above the buttons dims (after half a second, so
a short line doesn't flicker it).

The bottom screen never takes the controller: it doesn't take focus, and touches on it go only to
its own pages. Until a quick button is pressed it only reads the game, so the game runs as it would
without it. On the Thor (2027-01-01), flying over the world map at `--fps 60` with the chart open, it
showed 59.6 and 59.7 pictures a second, against 59.8 without the second screen: two to five pictures
in 26 seconds stood for one refresh more.

## How it works

- `src/features/companion/companion.c`: once a presented frame, on the game thread (the retrace
  hook in `src/host/vi.c`), it copies what the screen shows into a snapshot of 1360 bytes guarded
  by a sequence lock. It applies queued button commands at the same point, where the pad's combos
  act. While no second screen shows it (`CompanionPresentation` tells it), it skips all of this: on
  the Thor a frame's work in a room with a map took 152 µs with the screen and 0.5 µs without
  (2027-01-01).
- `companion_book.c`: what changes seldom, in a block of its own: the names of the regions, the
  places and the crew, and the inventory with its descriptions. It is written again when a hash of
  the inventory and the equipment changes. The texts are in the disc's language.
- **A ship battle:** both ships' HP come from the crew entries the game's screen reads. The game
  clears those only as the next ship battle is set up, long after it has freed the tasks they name,
  so an entry is read only once this battle's setup has run (`skies_ship_scene_resets`) and while
  its task is still the one in the scheduler's list.
- **The place in the heading** is, on the world map, the region under the ship, as the save menu looks
  it up. Elsewhere it is the scene's own name, the one a save state gets (`skies_state_area`). That is
  in English, but for the places that the world map names too, which are in the disc's language; a
  Japanese disc uses the names in the game's own warp list. What the save list would call a save made
  there won't do: a save point sets that name only as it is used, and it stays as the party goes on to
  other places. While a battle's results show, the game is back in the skies without the ship, and the
  page keeps the place and the chart it had. The other skies (the Dark Rift, for one) have a space of
  their own, so there the ship stays on the chart where it left the world map.
- **The party in a battle** is read from the battle's own members (`battle_members`), and the items
  from its own copy (`party_spirit`): the game writes what a battle cost back to its records only as
  it is won or left.
- **Save states:** a load puts other things in the game's memory where the companion had read some.
  `skies_companion_restart` then drops the map the minimap task last drew, the map on show and the
  keys of the decoded pictures, and the next frame reads them again. A state saved without the second
  screen could name a map that was freed since, and the game crashed on it. Where the ship was
  on the chart and the name of the place a battle is fought in are part of the state.
- **Nothing of the game is changed by looking.** Vyse's title is read from where the game last kept
  it: the function that works it out sets story flags.
- **The faces and names:** a battle's name tag is a picture with a portrait and, in the US game, the
  name. The companion decodes it when a slot's texture changes. The portrait has a 32x32 corner of the
  tag, but every common enemy's (and one boss's) fills only 24x24 of it, so the empty edge is cut off
  before it goes in its ring. The party's portraits are in the same tags of their battle models
  (`bchara/ma000.mld` on). The companion reads them from the disc image once, on a thread of its own,
  never through the game's disc reads, whose timing follows the console's.
- **The chart:** the save menu looks the region up in `/field/wmaparea.BIN`, which the game loads
  only while that menu is open. The companion reads its own copy of that 2 KB file on the same
  thread, and asks the game's own lookup (`worldmap_region_code_at_player`) with it. What is
  uncovered and which places are marked come from the story flags that the game's map screen reads.
  No map art ships with it.
- **The field's map:** the game's map record ("kmap", `minimap_task` in
  `src/game/field/route_markers.c`) has two textures, a bottom layer and the map. The game copies
  the map into a front image of its own and blanks it except for the 16 by 16 cells the player has
  walked near (`map_texture_copy_visited`). The companion takes the map the minimap task drew that
  tick (`skies_minimap_drawn`, which the task sets as it draws and the companion clears as it reads;
  the game's own `minimap_slots` and `minimap_active_task` can still point at a freed task after a
  room change), decodes both layers into ARGB when the front image changes (a hash of its 32 KB each
  frame), and places the player, the way they face and the destination with the game's own
  projection and turn (`minimap_point_from_world`, as `map_marker_draw_oriented` does). The decoded
  copy stays through a dialogue and a battle in the same room.
- `platforms/android/.../`: `CompanionPresentation.java` is the window, an Android `Presentation` on
  the presentation display that Android calls internal (`Display.getType`; where an app can't ask,
  the one named "Screen-2", the Thor's). It logs a display it passes over. `CompanionState.java`
  reads the blocks through JNI (`SkiesActivity.nativeReadCompanion` and its fellows),
  `CompanionBoard.java` lays out and draws the pages, `CompanionArt.java` holds the colours, frames
  and icons, all drawn in code. The headings use the launcher's typeface. The game is asked 25 times
  a second while a map or the chart is open, else about 12 times. A page is drawn again only when
  something on it changed.
- **The layout is written out on both sides.** A change to one is a change to both, and to the
  version number. `tools/android/test_companion_layout.py` (part of `tools/checks.sh`) works the
  offsets out from the C structures and compares them with the Java side's.

## Trying it out

`tools/android/companion_preview/preview.py` draws every page to a picture with no handheld and no
disc. It runs the app's own classes with Android's own drawing code on a computer:

```sh
python3 tools/android/companion_preview/preview.py                         # as on the Thor, 1240 x 1080
python3 tools/android/companion_preview/preview.py --size 1920x1080 960x640
python3 tools/android/companion_preview/preview.py --game                  # and the game's side, below
```

With `--game` it also fills the game's real structures with a made-up game, runs `companion.c` on
them, and checks that the app's classes read every value back as it was put in. That wants the
finished Linux build ([offline-bench.md](offline-bench.md), "Setting up").

It can't tell how the pages look on the handheld's glass, how touch feels, what the pages cost
there, or whether the disc's own pictures and names come out right. Those want the device.
