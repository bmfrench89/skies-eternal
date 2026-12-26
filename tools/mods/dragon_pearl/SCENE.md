# Dragon Pearl: what its battle scene does, and why

How Aika's S-move plays, frame by frame, and why each command of its two scene files is there:
`effects/bchara/ma0010_std.lua` (the scene, `scene(move(63))`) and `damage_std.lua` (what each
enemy plays as it is hit), both in `assets/mods/twin_dragon_pagoda`. What the commands do in
general is in the Six-Moon Tempest's notes ([SCENE.md](../six_moon_tempest/SCENE.md)); this page
says what is this move's own, and what was read in the code since.

What it rests on: the game's code, and a test program (not kept here) that ran the scene's real
pieces, cameras, lights, flash and stage fade over the pagoda's own arena and drew them with the
port's own renderer, with stand-ins for Aika and three enemies. It has not been played in a battle
yet. The last part lists what only that can settle.

Frames count from the scene's start, 30 a second. Places are Aika's: the origin under her feet,
+Z the way she faces, one unit the game's, Aika 18 tall.

## The beats

| Frames | Beat | What is seen |
| --- | --- | --- |
| 0 to 44 | **Sigil** | From above: a whirl of light opens under Aika, a key pattern and two dragons drawn in light round it, a border of clouds. The field goes under a night and a dark lake. The view sinks to a low place before her while the pearl wakes at her feet and rises over her head |
| 44 to 78 | **Flight** | From behind her: the gold dragon rises out of the sigil on her left, the silver one on her right, and the pearl flies out over the enemies |
| 78 to 112 | **Coil** | From the enemies' side: both wind round the pearl, Aika and her sigil small below |
| 112 to 146 | **Gold sweep** | Before the enemy line: gold comes down through it, silver behind it. Each leaves blows on the line and rings of light on the water |
| 146 to 183 | **Silver sweep** | From behind the line: both wheel round and come back |
| 183 to 240 | **Ring** | Low by Aika's side: the two close into one ring, head to tail, round the pearl, which swells while the rings of light go out one by one |
| 240 to 280 | **Fall** | From behind her: the pearl falls (240) and lands (252). A white flash, a burst, the hit. The light draws the dragons in (gone at 265), and gold and silver scales drift down |
| 280 to 310 | **The end** | The battle's own camera, the arena again through the thinning night, the last scales. Aika is let go at 306 |

## How a piece moves

Each piece is one model with a motion of its own in its file. Its command says when it starts and
finishes and nothing else: place, turn and size stay as they are, and `phase_step = 1.0` plays the
motion a row a frame, so row f shows at the scene's frame `start + f`. That is why the flight of
the dragons, the pearl's path and the falling scales are in the build scripts, worked out for
exactly these frames, and not in the Lua.

Three things follow from how the player works (`battle_attached_effect_tweaked_task`,
command_screen.c):

- At its last frame a motion starts over. So each one has `finish + fade_out - start + 2` frames
  or more, and the build stops if one has fewer.
- With `flags` 0 in the low nibble a piece takes Aika's place and heading once, on the frame it
  starts (`battle_effect_attachment_matrix_create`), and does not follow her. So the last scales
  fall to the end where they were, though she goes back to her own place at 306.
- In a frame the pieces move first, the camera after them, and the picture is drawn with the
  camera of the frame before. A beat's first picture is still the last view of the beat before.

## What is drawn when

First what is solid: the characters, the dragons, the pearl's ball, the scales. They hide each
other as things do. Then what is seen through, the farthest first, and nothing in this pass hides
what comes after it. "Farthest" goes by the place of a model's root, not by its corners
(`file_object_by_depth`, draw_command.c). The night is a dome round everything, so its root stands
2,400 units away and its one part comes back from there: it is always drawn first, and every light
is drawn over it.

`flags = 0x00800000` alone draws a piece that way. Adding 0x20000000 would put its solid parts
into the second pass too, and the far side of a dragon would show through the near one.

A command's `fade_in` and `fade_out` reach only corners that have no colour of their own
(pearl_file.py says why). Only the night is made without them, so only the night fades by its
command. Everything else opens, closes, thins or shrinks in its motion. Light that thins out
slowly ends as a row of dots, a dot being the least that can be drawn, so rings and rays close
fast at the end and are gone before that (`closing` and `hoop` in pearl_pieces.py).

## The commands of the scene

**`ranbu_haichi`** stands Aika at the world's (0, 0, 30), facing the enemies, until 306. The
enemies' half of the board then has its middle 55 ahead of her; the Tempest's notes have the sums.

**`stage_fade`** takes the arena away under the night and brings it back. The stage's pieces are
in two groups with numbers of their own, `threshold` and `action` for one, `threshold_14` and
`action_16` for the other, and the same again for the way back. Here both do the same: out from 4
over 16 frames, back from 281 over 16. How a piece goes depends on its kind:

- The kinds of stage_objects.c read the flag that `flags = 0x4000` holds, and count towards
  darkness instead of thinning out. The dark is a fog, though, and it is switched off again before
  the piece is drawn (`draw_context_apply`). So such a piece stays whole and is gone all at once
  when the count is up, and is whole again on the first frame of its way back.
- The kinds of pieces.c (`battle_stage_backdrop_motion`, `battle_stage_foreground_motion`) thin
  out, whatever the flag says.

Both have to happen where nobody sees it. So the night comes in from 4 to 20 and the stage is gone
at 20, when the night is whole over the floor and the view still looks down; a slower fade left
the arena's fence and pillars standing in the night from frame 22. The stage is back at 281, with
the first picture of the battle's own camera, and the night thins away over it from 278 to 298.

**`stage_light`** and **`chara_color`** turn the light on the fighters to moonlight, 8 to 276, and
give Aika the pearl's tint. The battle has one tint colour at a time, so the hit scene uses the
same one.

**`putmodel_minus`**, nine times: the pieces, with the frames of the table in
[README.md](README.md).

**`motion_camera`**, seven times: a camera a beat. Each has a key more than its beat has frames,
since its first is never shown, and `flags = 0x8000000` holds the last. While such a camera runs,
the battle thins out every character but Aika that is nearer than 19 units to the eye, along the
ground, and does not draw one nearer than 16 (30 and 28 for the large ones;
`battle_camera_fade_characters_near_eye`, battle_camera.c). So a friend who happens to stand where
the cameras of the flight, the ring and the fall are does not fill the view. Aika herself is never
thinned out, since the move is hers. So the gold sweep's camera goes round her, 17 units off, with
room for an arm and the boomerang whatever her motion does.

**`point_light`**, nine times: the light of the pearl and the dragons on Aika and the enemies. The
pieces do not need it, they carry their light in their own pictures. There are three slots, and a
light whose slot is still in use is never lit; a slot is free again `second_duration` frames after
`finish`. Slot 1 is the pearl's, 2 gold's and the burst's, 3 silver's.

**`se_request`**, eighteen times. The sounds are entries of the battle's own table, the ones the
Tempest plays, named at the top of the file: the sigil (4), the pearl (22 and 272), the dragons'
rushes (42, 50, 114, 120, 152, 158) and what they strike (128, 134, 162, 168), the wind of the
coil and the ring (80, 192), the fall and the burst (240, 252, 256). Nobody has listened to them
for this.

**`allhit`** from 248 at 7 units a frame: a ring that grows from the middle of the stage and hits
each enemy as it reaches it. The middle of the enemies' half is 25 from there, so the first hits
land at about 252, with the pearl.

**`texscreen`**: the white flash. It is added to the picture, all white until 254 and gone at 266,
and covers the change from the pearl to the burst.

**`system_camera`** from 280: the battle's own camera, as Rain of Swords and the Tempest end.

Every command but the sounds can be broken off (`control.abortable`). Nothing does so today: the
console's skip, which breaks a scene off on Start, is armed for the disc's 24 S-moves alone
(`battle_field_transition_start`, command_entries.c). With "Skip spells with Start" on, Start skips
this move as it skips a spell: the scene plays out fast behind a dark screen until the hit lands
(docs/fast-forward.md).

## The hit scene

Three commands, all with `slot = 2`, the only slot that a character plays while it is being hit
(`battle_command_params_apply_to_actor`, commands.c). Its frames count from the moment
that enemy is hit. The enemy takes the pearl's tint and loses it over 40 frames, a gold and a
silver claw cross on it (5001320, frames 0 to 20), and slot 3 gives it a short light. Enemies hit
close together share that one light: the first has it.

## To change something

- **When things happen:** `pearl_layout.py`, then the same rows at the top of the Lua file, then
  `build.py --write`. The build stops when the two do not agree. The lights, the sounds and the hit
  have their own frames in the Lua.
- **How the dragons fly:** the points in `pearl_flight.py`. Look at the coil and the ring after it:
  the bodies pass close there (1.3 units at frame 221).
- **A view:** its beat in `pearl_cameras.py`, a few eyes and targets that a smooth curve goes
  through. The build stops at a view that turns more than 12 degrees in a frame, and at an eye
  that comes nearer than 16 units to Aika or to a dragon's spine.
- **Lights, tint, sounds, the flash:** the Lua file alone; the archive stays as it is.
- **The move's numbers:** `tables/dragon_pearl.lua`.

`build.py --look` draws the storyboard without the game. `tests/effects/mod_moves_tests.c` holds
the Lua files, the tables and the archive together after any change.

## What only a run with the disc can settle

- Whether motion 64 is one of Aika's that suits a cast (`ma001_std.lua` says where to look for a
  better number), and how long it lasts beside the scene's 310 frames. The scene plays to its end
  even when her motion is over before it.
- When the first enemy is really hit. The enemies stand on their own cells, and the ring's middle
  is a number of the disc's that is taken for the middle of the stage.
- The sounds.
- The moonlight and the tint on real characters, and how strong the point lights are.
- A stage of the disc's: whether its floor and its sky go and come back as unseen as the pagoda's.
- How large enemies look. The claws are made for an enemy about 20 tall, and sit inside a much
  larger one.
- The power, 300, beside Aika's own moves.
