# The second screen (dual-screen handhelds)

On a handheld with a second display, such as the AYN Thor, the bottom screen can show what
the game is doing while you play on the top one. The launcher's Graphics page turns it on
and off ("Second screen", Android only, on by default). On the command line it's
`--companion`. With no second display it does nothing.

## What it shows

- **Header:** what the game is doing (on foot, in the skies, battle, ship battle), the gold,
  and the place: the name a save made there would get, as on the save screen. On the open
  sky that's the region the ship is over, as the save screen names it.
- **Scenes:** during a cutscene, a dialogue or a menu, everything above the buttons dims
  (after half a second, so a short line doesn't flicker it).
- **The party:** each member's level, HP and MP. In a battle, one line each, with the HP the
  battle shows.
- **In a battle:**
  - The Spirit gauge.
  - Each enemy, named in the game's own lettering (the US game draws enemy names as
    pictures, so the bottom screen copies the picture).
  - Six element chips: green, red, purple, blue, yellow, silver. A dim chip is normal damage.
    A bright chip with a factor ("x1.5") is a weakness. A dark one ("x.5", "0") is a
    resistance. The factor is what the game's damage code multiplies by.
  - The enemy's HP.
- **In a ship battle:** the crew's Spirit and both ships' HP, the numbers the game's own
  screen shows.
- **In the skies:** a map of the world's regions, coloured and named as the save screen
  names them, with the ship as a yellow dot. It's drawn from the game's own region grid
  (28 by 24 cells), read from your disc while the game runs; no map art ships with it.
- **On foot:** in a town or a dungeon that has a map (the small one at the bottom right of
  the game's screen), the same map, large, beside the party. It fills in as you explore,
  as the game's does. A yellow dot with an arrow shows where you are and which way you
  face; a pink dot is the destination the game marks, when it marks one. The game's own Z
  button still hides the small map on the top screen, so you can keep the map on the
  bottom one only. Rooms without a map show the party cards as before.
- **On foot in a mod's room without a map:** what the mod says of it, under the party: the room's name, and
  things to do, each with a ring that fills once it is done. In the Twin Dragon Pagoda these are the floor's
  two scales and its seal. They are `note:` lines of the mod's `mod.txt`
  ([modding/disc-mods.md](modding/disc-mods.md)).
- **Touch buttons:**
  - **Fast:** fast-forward until pressed again, at `--fast-forward`'s speed (2x without it).
  - **Save:** opens the save menu wherever save anywhere would. Needs save anywhere on, and
    lights only when a save can be asked for. On the world map it goes through the ship's own
    panel, so it stays dark where the story keeps Save off that panel.
  - **Battles:** random battles on or off, as the cheats menu's toggles.

The bottom screen never takes the controller: it doesn't take focus, and touches on it go
only to its buttons. Until a button is pressed it only reads the game, so the game runs as
it would without it. On the Thor it measured no cost: 58.4 fps in the intro's throne room at
60, against 58.3 without it.

## How it works

- `src/features/companion/companion.c`: once a presented frame, on the game thread (the
  retrace hook in `src/host/vi.c`), it copies what the screen shows into an 832-byte snapshot
  guarded by a sequence lock (both ships' HP come from the crew entries the game's screen
  reads). It decodes an enemy's name picture when the enemy's tag
  texture changes. It applies queued button commands at the same point, where the pad's
  combos act.
- The open sky's regions: the save menu looks the region up in `/field/wmaparea.BIN`, which
  the game loads only while that menu is open. The companion reads its own copy of that
  2 KB file straight from the disc image, once, on a thread of its own (never through the
  game's disc reads, whose timing follows the console's), and asks the game's own lookup
  (`worldmap_region_code_at_player`) with it.
- The field's map: the game's map record ("kmap", `minimap_task` in
  `src/game/field/route_markers.c`) has two textures, a bottom layer and the map. The game
  copies the map into a front image of its own and blanks it except for the 16 by 16 cells
  the player has walked near (`map_texture_copy_visited`). The companion takes the map the
  minimap task drew that tick (`skies_minimap_drawn`, which the task sets as it draws and the
  companion clears as it reads; the game's own `minimap_slots` and `minimap_active_task` can
  still point at a freed task after a room change), decodes both layers into
  ARGB when the front image changes (a hash of its 32 KB each frame), and places the player,
  the way they face and the destination dot with the game's own projection and turn
  (`minimap_point_from_world`, as `map_marker_draw_oriented` does). The decoded copy stays
  through a dialogue and a battle in the same room, so the screen doesn't flicker back to
  the party cards.
- `platforms/android/.../CompanionPresentation.java`: an Android `Presentation` on the
  presentation display ("Screen-2" first). It reads the snapshot ten times a second (twenty
  while a map is shown) through JNI (`SkiesActivity.nativeReadCompanion`,
  `nativeReadCompanionPictures`, `nativeReadCompanionFieldMap`) and sends button presses
  with `nativeCompanionCommand`.
- The snapshot's offsets are written out in both files. A change to one is a change to both,
  and to the version number.
