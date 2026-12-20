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
| Slow, fast | Hold B, hold Z | Hold Ctrl, hold Shift |
| Hide the HUD and text, then the player too, then show all | X | H |
| Back to the game's camera | Y | R |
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
   (`cull_test_bounding_sphere` answers "visible" for every model) and is kept by aurora's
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

Known limits (decision 0053, "Risks"): sprites and particles were turned toward the game's
camera when the tick was drawn, and show edge-on from the side; the sky dome is drawn round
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

- **Time of day** (Endymion, 2026-12-18): set the hour for the picture. The held tick is only
  replayed, so its sky colours and lighting are fixed when it is drawn; changing them means
  drawing the tick again with the game's time-of-day state changed for that one tick and put
  back after, or changing the kept tick's lights and fog in aurora's replay.
- **Live free look** (the design plan's option C): the free camera while the game runs.
- **Map warp** (the design plan's option E): a Tools page entry that moves the party.
