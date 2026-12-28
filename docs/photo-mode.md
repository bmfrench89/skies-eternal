# Photo mode

L + R + Y on controller 1, or P on the keyboard (unless the player put a GameCube control
on P: [controls.md](controls.md)), freezes the game and hands the player a
free camera: fly it anywhere (out of the room, through the walls, above the world map),
turn, roll and zoom it, hide the HUD, the text and the player, and save the picture. F12 saves the picture
on screen at any time, in photo mode or not. On by default (it changes nothing until it is
opened); `--no-photo-mode` turns it off. Decision [0053](decisions/0053-photo-mode.md) has
the why; `src/features/photo/photo_mode.cpp` the how.

Pictures go to `<user folder>/Screenshots/`, named by date and time
(`Skies 2026-12-18 14-03-22.png`), at the game's internal resolution with the port's post
effects (bloom, god rays, cel shading and the rest) and without photo mode's own overlay.

## Controls

| Action | Controller | Keyboard and mouse |
| --- | --- | --- |
| Open or close | L + R + Y | P (Escape also closes) |
| Move | Left stick; L and R triggers down and up | W A S D; Q and E |
| Look | Right stick | Arrow keys, or the mouse while the right button is held |
| Zoom (field of view) | D-pad up and down | Mouse wheel |
| Roll | D-pad left and right | Z and C |
| Time of day (the world map) | Hold Z, D-pad left and right | [ and ] |
| Slow, fast | Hold B, hold Z | Hold Ctrl, hold Shift |
| Hide the HUD and text, then the player too, then show all | X | H |
| Back to the game's camera and time of day | Y | R |
| Take the picture | A | Space or Return |
| Hide the help strip | Start | Tab |

While photo mode is open the keyboard's pad bindings are off, so W A S D move the camera and
not the stick. From the button until every button is let go after closing, the game sees
controller 1 released, so nothing pressed reaches the game, and a `--record-pad` recording
replays the same without photo mode.

## How it works

1. **Asked for.** The combo is read in PADRead, after the dialogue log and before
   `--record-pad` writes the controller. P comes from the window's events.
2. **One whole tick.** The next tick runs with the game's view culling off
   (`cull_test_bounding_sphere` answers "visible" for every model, and the particles the game
   leaves out past the edge of its screen are drawn, their state put back after) and is kept by aurora's
   frame replay, the one `--fps` uses, with or without `--fps`. Its stream then holds the
   whole scene, not only what faced the game's camera.
3. **Hold.** At the end of that tick the port stays inside VIWaitForRetrace
   (`fn_8023E460`). Every display frame it reads the controller, the keyboard and the mouse,
   moves the camera, and replays the kept tick under it (`aurora_replay_set_camera`,
   `aurora_replay_set_lens` for the zoom, the far plane and the fog, and for hiding,
   `aurora_replay_hide_task` and `aurora_replay_hide_2d`).
   Interrupts are still delivered, so MusyX's sound frames run and the music plays on;
   retraces are not, so nothing the game counts by them moves.
4. **Close.** The camera is cleared, culling is back on, and the game takes its next tick
   from where it stopped.

A tick can't be kept when it drew outside the GX stream (`aurora_replay_skip_tick`) or freed
and changed a block its stream read; photo mode then tries the next tick, and after 60
gives up with "Photo mode can't open here". Without a 3D view in the tick (menus, the
title) it still freezes and saves, but the camera stays.

The camera starts as the tick's last view, so opening changes no pixel. Each draw's far
plane, and its fog, move out by as far as the camera has flown from the game's eye: everything
the tick drew stays in range, and the scene round the game's eye stays fogged as the game
fogged it, instead of fading out as the camera pulls back. The sky dome and the moon ride
with the camera, so flying out of the dome never shows the empty background. The camera stays
within 1500 units of the game's eye: the cloud sea and the town skies are drawn round it too
and end, and from further out the picture is bare background. Movement speed is 100 units a second at the
game's eye and grows by 0.75 a second for every unit flown from it: a room is crossed in a
few seconds, and a pull-back over the world map takes a few more. (The far plane can't set
the scale: the game draws its view to 60000 in rooms and towns too.)

The hide levels go by the tick's tasks: level 1 leaves out the HUD's tasks (the battle
gauges, command wheel, status panel and portraits, the altitude and camera-angle panels, the
minimap) and every 2D draw made in no task (the message window, the port's own overlays);
level 2 the player too (Vyse on foot, the ship). A task's other 2D, such as a shadow's
finishing pass or a full-screen tint, stays. In cutscenes and battles Vyse is an actor of the
scene, not the player's task, so level 2 leaves him in.

Flat pictures (flames, smoke, sparks, glows) turn toward the photo camera. The game turned them
toward its own as it drew the tick, in some thirty places: the camera's angles added to a
rotation, copied into an object's, or read back from a matrix, or the angles from a point to the
camera's eye. A function that hands out the camera's angles or its eye notes the running task
(`facing_hooks.h`), and each position matrix such a task loads is looked at: one whose axis points
at the camera is marked in the stream with its origin (`src/features/graphics/facing.c`,
`aurora_replay_facing`). The replay turns the draws under it about that origin, from the tick's
camera to the photo's, as the game would have. The marks are written only in photo mode's tick,
and under the game's own camera they change nothing. `SKIES_FPS=facing=0` leaves them out, and
`SKIES_FPS=tasks=1,facecheck=1` logs each task's small flat draws that stood square to the camera
unmarked: a wall seen head on, or a picture this misses.

**Time of day.** On the world map the held tick can be drawn as at any hour of the day, with
`--day-night` or without it: sunrise is at 6, sunset at 21, and a full turn takes eight seconds.
The game doesn't run for it. What an hour changes in the picture is a few colours and one
direction, which the game blends each tick from the region's sky, cloud and light lists at the
ship's place; `skies_day_night_photo_set` (`src/features/worldmap/day_night.c`) blends the same
lists as the day and night cycle would have written them for that hour,
moonlight and rain included, and the replay draws the tick with the result:

- the fog's colour, the scene light's colour and direction and the ambient tint, wherever a draw
  uses them (`aurora_replay_relight`);
- the vertex colours of the sky dome, the cloud layers, the two mist strips and the storm walls,
  task by task (`aurora_replay_recolor_task`);
- the stars, whose pass marks its place in the tick even with none out, and the god rays' and the
  real clouds' sun: where it stands, its colour and its strength ([god-rays.md](god-rays.md)).

A cloud layer's or strip's alpha keeps the tick's shape. The clock itself doesn't move: closing
photo mode goes back to the hour it was. A model's vertex colours can go to the GPU as texture
coordinates (the dome's and the clouds' do), and the game turns the scene light with an object that
is itself turned, so the replay looks for both.

Checked by holding a daylight tick and turning it to an hour, against the game really held at that
hour (Mac, 2026-12-22): the pictures differ by 0.001 to 0.36 levels of 255 on average and by 12 at
most, over a rock field and a storm wall by day and at dusk, night and dawn.

**Effects drawn over the scene** run again over each picture, from where the tick ran them. Those
that look from the camera ask for the photo's: the stars turn with it, the real clouds march from
it, the god rays come from where the sun stands in it (`aurora_replay_picture`,
`aurora_replay_picture_move`), and the bloom, the ink and the pencil read depth by its lens. None of
this but the bloom and the ink under the game's own camera has been seen in a run yet.

Known limits (decision 0053, "Risks"): the sky dome is drawn round
the game's eye; only the tick's last view is replaced, so a second 3D pass keeps its own
camera; rooms built for a fixed camera have no back walls; in the opening cutscene, a shot
from high above shows white blocks at the edge of its sky.

## Scripted shots

`--photo-script <spec>` (or the environment variable `SKIES_PHOTO`) opens photo mode from a
script, for tests, the replay suite's `photo` session and the prototype runs:

    --photo-script "at=3200+5400,shots=0:0:0:0:1:0|90:0:0:0:1:0|180:-20:120:60:1:1"

- `at=<frame>[+<frame>...]`: open at these presented frames.
- `shots=<shot>[|<shot>...]`: at each opening, save these pictures and close. A shot is
  `yaw:pitch:back:up:zoom:hide`: degrees turned about the game's eye, then units moved back
  along the camera and up the world, the zoom (above 1 narrows the view), and the hide
  level (0 everything, 1 no HUD or text, 2 no player either). `0:0:0:0:1:0` is the game's own view.
  Three more numbers, `ahead:right:above`, turn the camera about that point of the game's view
  (units from its eye) instead of about the eye, to see a thing from its side:
  `90:0:0:0:1:0:300` circles what stands 300 units ahead. `SKIES_FPS=facing=2` logs where the
  flat pictures that turn with the camera are, in those numbers. A tenth is the hour on the world
  map (`0:0:0:0:1:0:0:0:0:21` is sunset), -1 for the tick's own; past midnight count on, 25 for 1.
- `glide=<frames>`: pass through all the shots in that many pictures instead of stopping at each,
  starting and stopping gently, saved as `glide_NNNNN.png` in `film=`'s folder (else `dir=`'s).
- `layer=<name>:<callback>[+<callback>...]`: the draws of the tasks with these callbacks (their
  function names, as `SKIES_FPS=tasks=1` logs them; `*` for every task no earlier layer names) are
  a layer, which a shot can lift out of the scene: `/<name>=<units up>` after its numbers. Two more
  settings go the same way: `/time=<n>`, how long a glide takes to come to that shot against the
  others (1), and `/hour=<hour>`. Not on Windows, whose build keeps no function names.

      --photo-script "at=2000,glide=600,layer=ship:player_ship_task,layer=sky:fld_colorsky_dome,layer=rest:*,shots=0:0:0:0:1:1|0:0:0:0:1:1/ship=900|0:0:0:0:1:1/ship=900/rest=2500|0:0:0:0:1:1/time=0.2"

  lifts the ship away, then everything but the sky, and snaps it all back.
- `dir=<folder>`: where they go (default `--capture-dir`'s folder, `captures`), as
  `photo_<frame>_<k>.png`.
- `hold=<seconds>`: stay open that long after the shots (the long-hold check).
- `audio=0`: deliver no interrupts while open.
- `press=<frame>[+<frame>...]`: open at these frames as the player does (the game sees the
  controller released until it closes), to test the controls rather than take shots.
- `drive=<step>[|<step>...]`: fly those openings with a scripted controller instead of the
  real one. A step is `frames:buttons:stickX:stickY:cstickX:cstickY:L:R` (buttons in hex,
  the PAD_* bits), held that many display frames, each counted as 1/60 s so the flight is
  the same on any machine. A saves to Screenshots, X hides, L + R + Y closes; if the steps
  run out with photo mode still open, it closes 120 frames later. The log notes where the
  camera ended.
- `film=<folder>`: save every driven frame there as `hold_NNNNN.png`, for a video.

    --photo-script "press=3200,drive=30:0:0:0:0:0:0:0|90:0:0:100:0:0:0:0|60:0:0:0:80:0:0:0|5:100:0:0:0:0:0:0|30:0:0:0:0:0:0:0|5:860:0:0:0:0:200:200|30:0:0:0:0:0:0:0"

  waits half a second, flies forward 1.5 s, turns right 1 s, takes a picture (A is 0x0100),
  and closes (L 0x0040, R 0x0020 and Y 0x0800: buttons 0x0860, with the triggers pressed).

`SKIES_FPS=tasks=1` logs the photo tick's drawing tasks by callback, as under `--fps`.

## Follow-ups

Ideas for later, not built:

- **Live free look** (the design plan's option C): the free camera while the game runs.
- **Map warp** (the design plan's option E): a Tools page entry that moves the party.
