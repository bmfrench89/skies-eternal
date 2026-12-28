# 0033: Load where saved swaps the load branch's placement, camera and colour

Status: accepted (2026-11-20)

With `--save-anywhere` (decision 0017) a save records the spot the player stood on, but a
load puts him where the scene's script says: on Alfonso's ship (route 101b) a save on the
lower balcony loads in the red save room, in Dolphin as in the port. Endymion asked for the
load to put him back where he saved.

**Decision:** an option, `--load-where-saved`, off by default, that lets the scene's load
run as retail and swaps three things it sets for its save point for the saved ones: the
placement, the camera and the scene's colour. Without the option nothing changes, and a
save made with it still loads in retail and Dolphin as an ordinary save.

## Why a load ignores the saved pose

save_restore_game_from_image restores the pose (image +0x16E8) into lbl_8030A794 and the
route-warp records (lbl_8030A77C, lbl_8030A764, lbl_803474AC), and sets the script
variable 15 to 20000. Every scene's start script branches on variable 15: 10000 (set by
battle_mode_state_machine and stage_handler_find, back from a battle) runs
`apply_route_snapshot` (command 0x9C -> saved_pose_apply), which puts the player on the
route-warp pose; 20000 runs the load branch, which places him with
`route_command_kind1(ground, x, y, z, heading)` at the scene's own spot (route_command_publish_kind1
-> lbl_8030A380, applied by player_apply_route_command), asks for a camera aimed at it and
sets the colour for the story's state. In me101b the load branch places him at (23.5, 64,
146.5) on ground 5 and calls `BBBBBBBBBB`, which turns on the red alert
(`fade_mode_on(250, 10, 10, …)`) while the story flag 0x9FC is set.

## What a spot needs besides its pose

Decision 0017 recorded that moving the player to the saved pose after the scene placed
him left the camera inside the save room's wall and the room's red light on him. The pose
was right; three other things were not, and none of them follows from the pose:

1. **The ground.** The placement's first argument is a mesh selector (the 0x34-byte ground
   probe record's +0x2A, at player +0x1B8). light_area_step follows it to pick the light
   area and which objects are drawn (light_area_switch_record marks them, fade_layer_object_shown
   shows only the marked ones). A pose written without it keeps the save room's ground
   and light: the balcony drawn as the save room, or black. The balcony is ground 7.
2. **The camera.** A field's camera is not a function of where the player stands. Script
   entries that trigger lines run set it as he walks: on the ship, line 6100 on the ladder
   down to the balcony runs entry M06100, `camera_effect3_delayed(20.77, 19.95, -91.79, …)`;
   M04104 at the door sets kind 3. The load branch's camera is the one for its save point.
3. **The colour.** The same kind of entries set the fade layer (lbl_80305BA8: mode, colour,
   ranges): walking out of the door, M04104 runs `fade_mode_on(200, 200, 250, …, -200, 0, 30,
   -600, 0.1)`, a pale blue; the load branch runs the red alert, `fade_mode_on(250, 10, 10,
   …, -1, 0.2, 30, -400, 0.3)`. Layer dumps: the walk's balcony has colour FAC8C8FF and
   ranges -200/0/-600/0.1, the load's 0A0AFAFF and -1/0.2/-400/0.3; mode, level and light
   area agree.

The camera and the colour are path state, so the save has to carry them.

## What it does

`src/features/saves/load_where_saved.c`, hooked in six places:

- **Saving** (save_build_image_from_game): writes the ground at image +0x1700, marked "LW"
  at +0x1702, and at +0x1720 a block, "LWB2": the camera request the camera last took
  (lbl_802E0084's 0x70 bytes, remembered in camera_apply_view_request), the live-camera
  snapshot a kind-0 request reads (lbl_8030CEA0 +0x18FC), the fade layer asked for
  (lbl_80305BA8 +0x00..+0x27), the scene's twelve light records (lbl_8030E830), the
  scripted light tracks (lbl_8030CEA0 +0xC68..+0x14AB) and the ship map shown
  (lbl_80346DC0). Not on the world map. When the camera is following the player (kind 1),
  the saved request asks for the angles it has at the save: camera_follow_step turns it
  behind the player as he walks, so the request that set it up only says where it started
  (on Crescent Isle, route 17, it faced Vyse from the front after a load). The request gets
  options 0x20 (the rotation at +0x34, from the camera state lbl_80302F18 +0x70), 0x400 (the
  pitch at +0x5A) and 0x800 (the distance limit at +0x5C, from +0xD0), and loses 8 and 0x10,
  which aim from a point and would win over 0x20. A kind-3 camera (it keeps the eye and the
  look-at point at fixed offsets from a base that trails the player, as in Nasrad's market)
  is saved with options 2 (the base, from the camera state +0xAC, as its anchor at +0x04)
  and 0x10 (the eye's offset, from +0x58, at +0x28): its setup otherwise puts the base on
  the player, and a load in the market came back framed 16 units off (eye x 210.0 against
  226.2 at the save; 2026-12-11).
- **Loading** (save_restore_game_from_image): reads them back and arms.
- **The placement** (player_apply_route_command): each one the scene publishes while
  variable 15 is 20000, on the saved route and letter, before its fade-in, takes the saved
  position and heading (a scene may place the player twice: route 17i places him at a
  default spot, then its load branch's). The ground is the floor under the saved pose:
  each loaded pool's each mesh is asked for its floor (ground_floor_position) from 8 above
  the saved height; the saved mesh wins within 4, else the nearest floor within 4. When no
  loaded floor is there, the saved pose goes on the ground the scene named, and the poll
  checks each frame: the Lower City inn basement (route 5b) loads its floor (pool 1)
  after the placement. When the floor appears, the probe is re-seated on it; when none
  has by the fade-in, the scene's placement is published again (lbl_8030A380), so he
  stands where retail puts him. A placement published before the fade-in but still waiting
  as it starts, because the script holds the player (Sailors' Island, route 4a), is swapped
  when the player task applies it (2026-12-26).
- **The camera** (camera_apply_view_request): between the placement and the fade-in each
  request becomes the saved one; if the scene asks for none, the saved one is asked for
  as the fade-in starts.
- **The walk-in** (script_actor_step, before it hands a script's message to the player):
  scenes with no load branch of their own (Nasrad's market, route 13c, and some forty
  others) run on a load the branch of whoever comes through the door: place him in the
  doorway, fade in, then walk him a few steps into the room (a path, messages 6, 7 and
  0x21) or set his pose there (message 4). He already stands on the saved spot, so in the
  market the walk had no length and its heading came out as 0: a save at 270° loaded
  facing 0° (script_cmd_move_keyed_track, at the fade-in, 2026-12-11), and a save 50
  units further in walked him back to the door. Until he has control, a move that ends
  within 48 units (the longest walk-in found is 40) of the scene's placement or of the
  saved spot is taken as done without running; a move that ends elsewhere is the scene's
  own staging and runs.
- **The colour and lights** (fade_layer_set_mode, the last step of a colour command, and
  the poll): until the fade-in, the saved fade layer is put back each time the scene sets
  one, with its tweens stopped, and the saved light records and the tracks of the point,
  ambient and directional lights (0 to 2) each frame. The numbered lights' tracks (3 to 6)
  belong to the scene's objects and stay the scene's. As the fade-in starts and when the
  player gets control, the light area is switched again (lbl_80305BE8 +0x28 = 0xFFFF),
  which re-marks the objects the scene made after the placement, and the saved ship map
  is shown (map_display_switch_ship, when the scene has that map's object).

A save without the block keeps the scene's camera, colour, lights and map: right near its
save point, not always elsewhere.

## Why these bytes

The image's +0x1700 is a halfword retail reads into lbl_803474AC[0] and never writes (it is
0 in every save read, the port's and Dolphin's), and +0x1720..+0x236F are never read or
written; they are zero in every save read. src/formats/save_data.c swaps +0x1700 as a
halfword (written in host order, it reaches the card in retail order) and leaves the block
alone, so the block is in host byte order; every port target is little-endian. Retail
reading a stamped save puts the ground selector into lbl_803474AC[0], the route-warp
ground that only command 0x9C reads: the same scene placement it would make anyway.

## Where it falls back

The scene's spot stands, and the log says why, when:

- the save holds no field pose (0, 0, 0): saved where the player is a ship in a field
  scene, such as the rift crossing (route 122a);
- no floor is under the saved pose by the fade-in;
- the save is on the world map (retail already puts the ship back: me099's load branch
  runs apply_route_snapshot, which reads the saved world-map pose);
- the scene places no one before its fade-in.

## Alternatives not taken

- **Moving the player after the scene placed him** (decision 0017's attempt): the old
  ground, camera, colour and lights stay. Moving the pose and the ground after the
  placement also lost to a snap back on the basement, where the floor loads late: the
  placement command is the game's own way and is the one used.
- **Running the battle-return branch** (variable 15 = 10000, which places the player by
  the saved pose): it skips what each scene's load branch sets up (objects, music, flags
  for the story's state).
- **Replaying the trigger lines between the save point and the spot**: the scripts don't
  record which ones ran, and some do more than set the camera.
