# Camera control

`--camera-control` (launcher: Gameplay, Camera control) gives the on-foot camera the two
movements the console leaves out. Off by default: without it the camera is the console's
and a recorded session replays as it was played.

| Input | Console | With `--camera-control` |
| --- | --- | --- |
| Right stick left and right, or L and R | turns the camera round Vyse | the same |
| L + R | swings it back behind him | the same, and puts the tilt and zoom back |
| Right stick up and down | nothing on foot | tilts the camera (up looks up; `=inverted` the other way) |
| D-pad up and down | walks Vyse, as the stick does | zooms (up comes closer); the D-pad no longer walks him |
| Keyboard | C stick is I, K, J, L; D-pad is T, G, F, H; L and R are Q and W | |

The console makes a held D-pad the main stick (`controller_update_directions`), so it
walks Vyse. With the option, on foot with free control and the follow camera, it does
not, and its up and down zoom (Endymion, 2026-11-24: the stick walks him). Menus,
dialogue choices, battles, the world map and rooms with a fixed camera keep the D-pad as
the console has it. Z was the first zoom button (Z + stick), but Z on foot is START,
which toggles the minimap (`minimap_toggle_on_start`; the title has `controller_read_pads`
mirror the two), so every zoom flashed the minimap (seen on the Mac, 2026-11-24).

## What the console's camera allows

Read from `src/game/field/field_camera.c` and `camera_kinds.c` (not yet from a run):

- **On foot the game uses the follow camera** (kind 1, `camera_follow_step`). It sits
  behind Vyse at a distance (+0xD0: 50 units, or the area's own when its camera request
  sets flag 0x800) and eases its pitch toward a wanted angle (+0x104: the area's angle
  +0x100, -0x800 or about 11 degrees down unless the request sets flag 0x400, plus a
  share of the ground's slope ahead, `camera_input_step_ground`).
- **Only the turn is the player's.** `camera_input_step` reads the C-stick's X, else
  the analog R, else the analog L, as a turn of up to about 690 units (of 0x10000) a
  tick; L and R held together swing the camera back behind him. The C-stick's Y is read
  only by the ship (climbing) and the battle camera.
- **Two probes place the eye** (`camera_probe_step_toward`, `camera_probe_resolve`):
  they reach out to the distance at the eased pitch, step the probe through the ground
  and ceiling heights, and pull it in where a wall or a 0x1800 object blocks it.
- **Other rooms use other kinds**: a fixed eye (2, 5), fixed offsets from Vyse (3),
  rail paths (7), and scripted views. Kind 11 is a simpler player-turned view; which
  scenes use it is not worked out. Kind 12 is the first-person look (Y).

## How it works

`camera_follow_step` hands the wanted angle and the distance to
`skies_camera_control_apply` (`src/features/camera/camera_control.c`) before its probes
run and puts the area's values back after them. So the record keeps the area's values,
the tilt and zoom live in the feature (carried from area to area until L + R), and the
probes treat the new angle and distance as they treat the console's: their easing
smooths a change, and walls and ceilings pull the eye in as before.

- Tilt: up to about 39 degrees above the area's angle and 11 below, never steeper than
  67.5 degrees down or more than 5.6 below level. About 42 degrees a second at full throw.
- Zoom: half to 1.6 times the area's distance, 2.5% a tick while the D-pad is held.
- Standing still, the console's step takes its mode 2 (`camera_follow_heading_step`),
  which writes the pitch only when the heading changes and lets the distance only
  shrink: the first version's tilt and zoom out did nothing until Vyse moved, and a low tilt then
  turned pulled the eye into the back of his head (Mac run, 2026-11-24, Crescent Isle
  village). For 45 ticks after a tilt, zoom or reset, a standing player's step runs the
  full resolve (`camera_follow_heading_resolve`, as `camera_follow_dispatch` does while
  he walks) in place of the heading step. Forcing the step's mode 3 instead, the first
  fix, skipped the player tracking in modes 0 and 2, so any tilt or zoom while walking
  left the camera behind until the 45 ticks ran out (second Mac run). After a reset
  standing still the camera settles at the area's full distance, as the console's does
  once he walks, a little further back than its still view.
- Input counts only when the console's step reads its own turn input (no camera flag
  0x10, no script holding the player) and the player has free control (`lbl_803473EC`
  clear), so cutscenes, messages and menus never move it. The tilt and zoom still apply in a
  cutscene that keeps the follow camera.

Tested on the Mac (2026-11-24, macos-release, the same pad files with and without the
option, captures compared pixel for pixel; Crescent Isle village, the Lower City inn's
basement, Soltis, the world map): idle, and walking with the stick alone, the option
changes no pixel; tilt and zoom are smooth walking and standing, stop at their limits and
do not clip; the D-pad still moves the field menu's cursor, the first-person look, the
ship's camera views and Vyse in a fixed-camera room; Z still toggles the minimap; fixed
cameras are unchanged.

Not covered: the fixed and rail cameras (rooms framed on purpose, where turning would
show what the room's designers left out), kind 11, and the world map's ship camera.

## Field of view

`--field-of-view <percent>` (launcher: Gameplay, Field of view; the cheats menu's Tools page
changes it during play) widens every 3D view, on foot, on the world map, in battles and in
scenes, or narrows it below 100. The camera's view angle passes through
`skies_camera_field_of_view` on its way to `view_set_field_of_view`
(`render_camera_look_through`), which keeps the half-angle's tangent at the percent of the
game's: at 120 the screen shows a fifth more across and up and down. The game's camera
records keep their angles; its culling and the screen positions it works out for name
plates and cursors follow the projection it builds from the wider angle. 100, the default,
passes the angle through untouched. Not yet run.

## Smooth motion

The hook sits inside the follow camera's tick, so `--fps` blends it as it blends the
console's camera, and step 4 of true-high-fps (the field
camera at the display's rate) takes it along when it converts `camera_follow_step`:
the input read moves with the step.
