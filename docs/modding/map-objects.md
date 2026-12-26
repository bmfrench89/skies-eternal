# Map object kinds and parameters

Generated from `config/map_objects.json` by `tools/scripting/map_objects.py`; do not edit.
How the map files are extracted, edited and played is in [../map-objects.md](../map-objects.md).

Each object in a map file has a `kind`, written `kinds.<name>`. The game finds what an object does
by its record's name in the route object table `lbl_802E2888`; the handler column is the port's
function for it. Parameters are written by name where one is known and `p<index>` otherwise;
`p0` is the parameter list's first word (+0x04 in the list). A name is accepted in place of
`p<index>` and the other way round, so a file keeps loading when a parameter gets a name.

## Parameters every kind has

Unless a kind names the same index for itself:

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 0 | `parent` | int | The key of the record this object belongs to, -1 for none. An object with its own ground spawns under that record's task, so it rides with it; people also stand on that record's floor (field_data_spawn_objects, npc_walker_task). |
| 5 | `draw` | hex | How the object is drawn, copied to its draw flags (+0x176) when it spawns. A low byte of 9 or more hides the object (+0x04 = 0) and takes 9 off. The low seven bits then pick the drawer: 0 lit by light bank 1, 1 plain (no light), 2 lit by light bank 2, 3 effect, 4 nothing drawn; 5 to 8 are as a rule taken as 0 to 3. High bits: 0x8000 a hard cut-out (only texels of half alpha or more are drawn, and 0x1000 is ignored); 0x1000 its see-through parts are sorted and drawn after the solid things; 0x4000, with 0x1000, writes no depth for them (spawned_task_init_object, model_draw_with_staged_command, scene_render_layered_pass). Apart from this word: in a kind that has collision, a child of the model's root with 8 vertices, or 24 at 8 places, is taken for a box to touch, and the root's children are not drawn (collision_list_from_tree, collision_list_build_attach). |
| 6 | `p6` | int | Not 0: clears the object's +0x2C when it spawns (spawned_task_init_object). |
| 7 | `p7` | int | Copied to the object's +0x16E when it spawns (spawned_task_init_object). |

## Kinds

### System

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.pla_default_act` | `plaDefaultAct` | `pla_default_act_handler` | Does nothing (the table's first entry). |
| `kinds.stage5555` | `stage5555` | `toggle_button_task` | A debug switch: controller 1's button 0x100 toggles the flag vnn and vn8 objects read. |
| `kinds.vnn` | `vnn` | `toggle_object_task_when_on` | Drawn while the stage5555 switch is on. |
| `kinds.vn8` | `vn8` | `toggle_object_task_when_off` | Drawn while the stage5555 switch is off. |
| `kinds.stage0122` | `stage0122` | `player_present_flag_task` | Sets a flag once the player object exists. |
| `kinds.housi` | `housi` | `housi_handler_empty` | Does nothing. |
| `kinds.hikaritubu` | `hikaritubu` | `hikaritubu_handler_empty` | Does nothing. |
| `kinds.kmap` | `kmap` | `minimap_task` | The field map screen (minimap). |
| `kinds.kmodel` | `kmodel` | `map_trail_task` | The trail drawn on the field map screen. |
| `kinds.hakken_texture` | `hakkenTexture` | `screen_picture_actor_task` | A picture drawn on screen (the discovery screen). |
| `kinds.advertise_exit` | `advertise_exit` | `scripted_scene_exit_task` | Runs its script, then on A or START fades out and leaves the scene. |

### People

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.obj_player_act` | `objPlayerAct` | `obj_player_act_task` | The player character on foot. |
| `kinds.obj_people_act` | `objPeopleAct` | `player_stand_in_child_start_task` | A stand-in for the player: from its first frame it runs as the player stand-in (records with a key of 10000 or more and no kind of their own run the same task). |
| `kinds.playersub` | `playersub` | `scripted_stand_in_task` | A scripted stand-in for the player; the player comes back when it ends. |
| `kinds.man` | `man` | `npc_walker_task` | A townsperson who walks about their home spot and talks. |
| `kinds.pchangemot` | `pchangemot` | `route_following_task` | A person or object following a route. |
| `kinds.motrand` | `motrand` | `route_idle_wander_task_short` | Idles and wanders (short). |
| `kinds.motrandse` | `motrandse` | `route_idle_wander_task_twin` | Idles and wanders (twin of motrand). |
| `kinds.pcharand` | `pcharand` | `route_idle_wander_task` | Idles and wanders about its spot. |
| `kinds.pcharandever` | `pcharandever` | `route_wander_resumable_task` | Wanders, and picks up where it stopped. |
| `kinds.timing_pmot` | `timingPmot` | `route_patrol_task` | Patrols on a timer. |

### World map

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.stage0099` | `stage0099` | `map_cell_grid_task` | The world map's cell grid: names every cell, starts a loader for each and fades in when none is loading. |
| `kinds.fld_ship` | `fldShip` | `player_ship_task` | The player's ship on the world map. |
| `kinds.fld_island` | `fldIsland` | `map_cell_follower_delayed` | An island or other scenery kept in its world-map cell as the cells shift around the ship (follows a frame late). |
| `kinds.fld_goscript` | `fldGoscript` | `map_cell_relative_object_task` | Scenery kept at its saved offset within its world-map cell as the cells shift around the player. |
| `kinds.fldbase_island` | `fldbaseIsland` | `map_cell_follower_delayed_b` | As fldIsland (another table entry for the same task). |
| `kinds.fld_sky` | `fldSky` | `player_centred_object_task` | Kept at the player's position and drawn in the scene's ambient colour: a sky dome. |
| `kinds.fld_cloud` | `fldCloud` | `scrolling_floor_follower_task` | A flat layer that stays at the player's x and z and scrolls its texture by how far the player moved, so it seems to stay put. |
| `kinds.fld_cloud_scroll` | `fldCloudScroll` | `scrolling_floor_follower_task_b` | As fldCloud (another table entry for the same task). |
| `kinds.fld_cloud_scroll2` | `fldCloudScroll2` | `scrolling_floor_follower_task_a` | As fldCloud (another table entry for the same task). |
| `kinds.no_putfld_island` | `NoPutfldIsland` | `route_task_release_forward` | Releases itself at once: a placed island that is not shown. |
| `kinds.fld_wall` | `fldWall` | `map_cell_follower_delayed_a` | As fldIsland (another table entry for the same task). |
| `kinds.fld_kaminari` | `fldKaminari` | `field_object_spawn_flashes` | Spawns lightning flashes. |
| `kinds.fld_storm2` | `fldStorm2` | `map_cell_scenery_task` | World-map scenery kept in its cell. |
| `kinds.fld_moon` | `fldMoon` | `sphere_riding_object_task` | Drawn with flat light at a height that follows a sphere around the player: a moon. |
| `kinds.fld_aster` | `fldAster` | `map_cell_follower_task` | World-map scenery kept in its cell. |
| `kinds.fld_multiple` | `fldMultiple` | `ship_orbiting_follower_task` | Circles after the ship. |
| `kinds.fld_manship_a` | `fldManshipA` | `six_state_ship_route_task` | A ship on a route (six states). |
| `kinds.fld_manship_b` | `fldManshipB` | `restarting_ship_route_task` | A ship on a route that restarts. |
| `kinds.fld_manship_c` | `fldManshipC` | `pursuer_ship_task` | A ship that pursues the player. |
| `kinds.fld_manship_d` | `fldManshipD` | `signed_cursor_ship_route_task` | A ship on a route walked by a signed cursor. |
| `kinds.fld_flycloud` | `fldFlycloud` | `surface_trail_spawner_task` | Trail particles spawned as the ship moves. |
| `kinds.fld_hakken2` | `fldHakken2` | `fld_hakken2_box_task` | A discovery box sized by its parameters. |
| `kinds.fld_efcontrol` | `fldEfcontrol` | `field_ambience_task` | The world map's ambience: fades music tracks by how close the ship is to points on the map. |
| `kinds.kyori_b` | `kyoriB` | `wrapped_distance_fade_task` | Fades by its distance across the map's wrap. |
| `kinds.fld_hakken` | `fldHakken` | `discovery_box_grid_task` | A discovery: the box on the world map that finds it. |
| `kinds.fld_storm1` | `fldStorm1` | `fld_storm1_wall_task` | The pale walls that edge the open sky. |
| `kinds.fld_aster_wall` | `fldAsterWall` | `fld_aster_wall_task` | The rock fields' small pebbles. |
| `kinds.fld_gansyo` | `fldGansyo` | `shimmer_mesh_actor_task` | A shimmering mesh. |
| `kinds.fld_fish1` | `fldFish1` | `sky_fish_shoal_task` | A shoal of sky fish whose fish wander on their own. |
| `kinds.fld_fish2` | `fldFish2` | `sky_fish_school_task` | A school of sky fish. |
| `kinds.fld_silver_shild` | `fldSilverShild` | `world_cell_dome_task` | A dome kept in its world cell. |
| `kinds.fld_name` | `fldName` | `world_cell_marker_task` | A place name kept in its world cell, shown across the map's wrap. |
| `kinds.fld_manship_e` | `fldManshipE` | `guarded_ship_route_task` | A ship on a route that guards. |
| `kinds.fld_manship_f` | `fldManshipF` | `field_ship_route_saved_task` | A ship on a route that saves where it is. |

### Moving around

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.hasigo1` | `hasigo1` | `hasigo1_handler_task` | A ladder (its task only tears down; the player's climbing code reads it). |
| `kinds.hasigo2` | `hasigo2` | `hasigo2_handler_task` | A ladder, second kind (its task only tears down). |
| `kinds.hasigo3` | `hasigo3` | `hasigo3_handler_task` | A ladder, third kind (its task only tears down). |
| `kinds.rope1` | `rope1` | `rope1_handler_task` | A rope (its task only tears down). |
| `kinds.rope2` | `rope2` | `rope2_handler_task` | A rope, second kind (its task only tears down). |
| `kinds.untei` | `untei` | `untei_handler_task` | Its task only tears down (read by other code). |
| `kinds.noritama` | `noritama` | `scripted_route_collision_task` | A scripted object with collision you can ride. |
| `kinds.tamaue` | `tamaue` | `carried_object_route_task` | An object carried on the ship. |
| `kinds.kisiue` | `kisiue` | `scripted_collision_object_task` | A scripted object with collision, re-seated when its script is ready. |
| `kinds.line_put` | `linePut` | `route_path_task` | An object on a path: runs set-up commands (the command stream from parameter 8), then follows its path. Reads a command stream from word 8. |
| `kinds.train` | `train` | `path_follower_bobbing_task` | Follows a path with a bobbing rider. |
| `kinds.train_pic` | `trainPic` | `path_follower_task` | Follows its lead object along a path (moves only in stages 107d and 209a). |
| `kinds.mtrain` | `Mtrain` | `bobbing_follower_lead_task` | The lead of a bobbing path follower. |
| `kinds.ground` | `ground` | `platform_actor_task` | A platform that carries what stands on it. |
| `kinds.kagi` | `kagi` | `vertical_loop_mover_task` | Moves toward a height offset at a steady speed and jumps back to its start. |
| `kinds.hasi` | `hasi` | `player_scrubbed_motion_task` | A bridge or lever whose motion follows the player along a line. |
| `kinds.motmv` | `motmv` | `motion_step_mover_task` | Plays its motion and steps its position and rotation each time it completes. |

### Doors and exits

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.salenter` | `salenter` | `map_exit_route_task` | An entrance zone: when the player touches it they move to its exit record (parameter exit) and the map changes area. |
| `kinds.salexit` | `salexit` | `salexit_handler_task` | Where a salenter zone sends the player; its parameters name the area entered. |
| `kinds.salout` | `salout` | `salout_handler_task` | Watches the player leave its floor and then selects its own route. |
| `kinds.kdoor1` | `kdoor1` | `route_callback_task` | A door that runs a callback when touched. |
| `kinds.door2` | `door2` | `sliding_object_task` | A sliding door or panel. |
| `kinds.fstone` | `fstone` | `door_actor_task` | A door actor. |
| `kinds.house` | `house` | `gate_threshold_task` | A building front that fades in or out by its gate record. |
| `kinds.housein1` | `housein1` | `housein1_handler_task` | A doorway into a building (gate task, first set of callbacks). |
| `kinds.housein2` | `housein2` | `housein2_handler_task` | A doorway into a building (gate task, second set of callbacks). |
| `kinds.hload` | `hload` | `route_loader_task` | Loads the rooms behind a door when needed. |
| `kinds.doorwall` | `doorwall` | `doorwall_handler_task` | A scripted door or wall (the motscpt task). |

### Scenery

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.kyori_a` | `kyoriA` | `route_following_task_forward` | Follows a route (as pchangemot). |
| `kinds.walluv` | `walluv` | `scripted_scrolling_object_task` | A scripted object whose texture scrolls by parameters scroll_u and scroll_v each frame. |
| `kinds.wallmot` | `wallmot` | `textured_route_object_task` | Reads two model words and two parameters at the start, then only draws. |
| `kinds.map_draw_mod` | `mapDrawMod` | `map_draw_mod_handler` | Drawn with deferred fog. |
| `kinds.mod2p` | `mod2p` | `plain_route_object_task` | A plain object: drawn, no behaviour of its own. |
| `kinds.stage0107` | `stage0107` | `stage0107_route_script` | Runs a phased path driver (stage 107). |
| `kinds.stage0209` | `stage0209` | `stage0209_route_script` | Runs a phased path driver (stage 209). |
| `kinds.pchangeuv` | `pchangeuv` | `animated_texture_actor_task` | An animated texture. |
| `kinds.chgptnmat` | `chgptnmat` | `modlight_object_task` | An animated texture on a map object. |
| `kinds.modlight` | `modlight` | `path_looping_object_task` | Moves along its path, wrapping at the end, at a rate in percent. |
| `kinds.motloop` | `motloop` | `motion_sequence_task` | Plays a table of motions in turn while scrolling its texture. |
| `kinds.onepic` | `onepic` | `onepic_task` | A scripted object that runs its script and is drawn. |
| `kinds.roll1` | `roll1` | `scripted_spinner_task` | Runs its script and spins about one axis. |
| `kinds.rollax` | `rollax` | `scripted_offset_spinner_plain_task` | Spins its offset rotation without a motion. |
| `kinds.rollmot` | `rollmot` | `scripted_offset_spinner_task` | Runs its script and motion and spins its offset rotation. |
| `kinds.wall` | `wall` | `route_parameter_get` | A static piece of the map: drawn, optionally with a hard cut-out, optionally for a limited time. |
| `kinds.motscpt` | `motscpt` | `motscpt_route_task` | A scripted object (the most common kind after effects). |
| `kinds.motscpt_col` | `motscptCol` | `attached_model_route_task` | A scripted object with an attached model. |
| `kinds.modifi` | `modifi` | `modifi_handler_task` | A script-driven object (modifi2 without the motion step). |
| `kinds.modifi2` | `modifi2` | `modifi2_handler_task` | A script-driven object that advances its motion every frame. |
| `kinds.general_alpha` | `GeneralAlpha` | `proximity_event_object_task` | An object that does something when the player comes near. |
| `kinds.fld_general` | `fldGeneral` | `cued_scripted_actor_task` | A scripted actor started by a cue. |
| `kinds.fld_general_alpha` | `fldGeneralAlpha` | `faded_sorted_scripted_actor_task` | A scripted actor, faded and depth sorted. |
| `kinds.fld_general_ar` | `fldGeneralAR` | `faded_scripted_actor_task` | A scripted actor, faded. |

### Ship battles

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.append` | `append` | `battle_ship_link_route_object` | Links itself into the chain of another record and registers its textures. |
| `kinds.nametag` | `nametag` | `ship_party_register_record_value` | Registers a value for the ship battle's party records. |
| `kinds.eff_ropeact` | `eff_ropeact` | `ship_route_resource_task` | A ship battle rope effect. |
| `kinds.pad_vibration` | `PadVibration` | `ship_pad_vibration_script_task` | Rumbles the controller from a script. |
| `kinds.sb_tama00` | `sb_tama00` | `sb_tama00_route_task` | A ship battle shot. |
| `kinds.sb_tama01` | `sb_tama01` | `ship_shot_tama01_route_task` | A ship battle shot (second kind). |
| `kinds.sb_ship00` | `sb_ship00` | `ship_shp_task` | A ship in a ship battle: follows its route, banking and pitching. |
| `kinds.sb_fun` | `sb_fun` | `ship_actor_follow_slot_rotated_task` | A ship part that follows a slot, rotated. |
| `kinds.sb_rudder` | `sb_rudder` | `ship_actor_follow_slot_animated_task` | A ship part that follows a slot, animated. |
| `kinds.sb_window` | `sb_window` | `ship_actor_follow_leader_swing_task` | A ship part that follows its leader and swings. |
| `kinds.sb_wing` | `sb_wing` | `ship_actor_follow_leader_animated_task` | A ship part that follows its leader, animated. |
| `kinds.sb_other` | `sb_other` | `ship_actor_follow_leader_task` | A ship part that follows its leader. |
| `kinds.sb_gun` | `sb_gun` | `ship_gun_turret_task` | A gun turret. |
| `kinds.sb_lgun` | `sb_lgun` | `ship_two_cannon_attack_task` | A pair of cannons. |
| `kinds.sb_point` | `sb_point` | `ship_follow_side_transform` | A point that follows its side's position. |
| `kinds.sb_tama` | `sb_tama` | `ship_object_lifecycle_step` | A ship battle object's lifecycle. |
| `kinds.sb_root` | `sb_root` | `ship_object_lifecycle_step_twin` | A ship battle object's lifecycle (twin of sb_tama). |
| `kinds.sb_croot` | `sb_croot` | `ship_route_state_task` | A route state. |
| `kinds.sb_enemy02` | `sb_enemy02` | `ship_route_slot_task` | An enemy ship's slot. |
| `kinds.sb_arm` | `sb_arm` | `ship_selector_follower_task` | Follows a selector. |
| `kinds.sb_enemyxx` | `sb_enemyxx` | `ship_actor_task_work_block` | An enemy ship actor. |
| `kinds.sb_ene_partsxx` | `sb_ene_partsxx` | `ship_escort_task` | An escort. |
| `kinds.sb_geff_smoke3` | `sb_geff_smoke3` | `ship_smoke_emitter` | Smoke that keeps emitting particles. |
| `kinds.sb_geff_man` | `sb_geff_man` | `ship_sequence_task` | A ship battle sequence. |

### Chests and switches

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.treasure` | `treasure` | `event_flag_motion_task` | A treasure chest: shows open when its chest flag is set, and plays its motion when the flag changes. What it holds is not in this list. |
| `kinds.lockfstn` | `lockfstn` | `trigger_object_step` | A trigger object that steps when the player touches it. |
| `kinds.onemotion` | `onemotion` | `one_motion_actor_task` | Plays its motion once when its sync record asks, then sets a game flag. |
| `kinds.esahaiti` | `esahaiti` | `esahaiti_task` | The Moonfish feeding spot: reacts to the player coming near. |
| `kinds.moonfish` | `moonfish` | `field_puzzle_controller_task` | A field puzzle controller. |

### Effects

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.deformv` | `deformv` | `light_effect_task` | A light effect driven by a command stream. Reads a command stream from word 8. |
| `kinds.drop` | `drop` | `particle_spawner_task` | Spawns particles from a command stream. Reads a command stream from word 8. |
| `kinds.fscranim` | `fscranim` | `overlay_actor_task` | A screen overlay actor driven by a command stream. Reads a command stream from word 8. |
| `kinds.promi` | `promi` | `lobber_task` | Lobs projectiles on a timer. |
| `kinds.smoke1` | `smoke1` | `rising_particle_spawner_task` | Spawns rising particles every few frames. |
| `kinds.yuki` | `yuki` | `route_spawner_task` | Spawns route objects (snow). |
| `kinds.tamaoti` | `tamaoti` | `falling_object_task` | A falling object that lands with a shake, a sound and a rumble. |
| `kinds.eff_man2` | `eff_man2` | `sync_sequence_task` | An effect sequence driven by sync messages. |
| `kinds.eff_man` | `eff_man` | `sync_sequence_task_twin` | An effect sequence driven by sync messages (the table lists this name twice). |
| `kinds.eff_camera` | `eff_camera` | `sound_fade_effect_task` | Fades a sound with the camera. |
| `kinds.eff_smoke` | `eff_smoke` | `particle_burst_emitter_task` | A burst of particles. |
| `kinds.eff_smoke2` | `eff_smoke2` | `smoke_emitter_task` | A smoke emitter. |
| `kinds.eff_smoke3` | `eff_smoke3` | `burst_emitter_task` | A burst emitter. |
| `kinds.eff_smoke3clip` | `eff_smoke3clip` | `countdown_child_emitter_task` | A burst emitter with a countdown. |
| `kinds.eff_putmodel` | `eff_putmodel` | `geometry_particle_emitter_task` | Particles made of geometry. |
| `kinds.eff_putmodel2` | `eff_putmodel2` | `model_particle_emitter_task` | Particles made of models. |
| `kinds.eff_putmodel3` | `eff_putmodel3` | `snapshot_effect_task` | A model snapshot effect (the most common kind on the disc). |
| `kinds.eff_putmodel_ex` | `eff_putmodelEx` | `putmodel_ex_task` | A model effect with its own set-up. |
| `kinds.eff_sparc_line` | `eff_sparcLine` | `spark_trail_emitter_task` | A trail of sparks. |
| `kinds.eff_sparc_anim` | `eff_sparcAnim` | `trail_burst_emitter_task` | A burst of trails. |
| `kinds.eff_sprite2d` | `eff_Sprite2D` | `fullscreen_quad_effect_task` | A 2D overlay that fades over the screen with an animated, scrolling texture. |
| `kinds.eff_sprite3d` | `eff_Sprite3D` | `quad_effect_clock_task` | A textured quad effect. |
| `kinds.eff_mot_light` | `eff_motLight` | `light_track_effect_task` | Plays a light track in the scene's lighting. |
| `kinds.eff_poly_board` | `eff_polyBoard` | `ribbon_trail_task` | A ribbon trail. |
| `kinds.eff_poly_board2` | `eff_polyBoard2` | `trail_effect_task` | A trail. |
| `kinds.eff_grum` | `eff_Grum` | `arc_effect_task` | An arc. |
| `kinds.eff_silver_shild` | `effSilverShild` | `radial_mesh_task_twin` | A radial mesh (twin of mapSilverShild). |
| `kinds.map_silver_shild` | `mapSilverShild` | `radial_mesh_task` | A radial mesh. |
| `kinds.eff_ss_control` | `eff_SS_Control` | `timeline_effect_task` | Steps a timeline of effects. |
| `kinds.eff_ss_cntrl2` | `eff_SS_Cntrl2` | `radial_ring_tint_task` | Tints the radial ring. |
| `kinds.eff_light_locus` | `Eff_LightLocus` | `light_locus_task` | A light trail. |
| `kinds.eff_screen_fx1` | `Eff_ScreenFX1` | `screen_fx1_handler` | A full-screen effect. |
| `kinds.eff_sham_lens_fx` | `Eff_ShamLensFx` | `lens_fx_task` | A lens effect. |
| `kinds.eff_fade_wipe` | `Eff_FadeWipe` | `fade_wipe_task` | A fade or wipe of the screen. |
| `kinds.fld_touch` | `fldTouch` | `field_spray_task` | Spray where the ship touches a surface. |
| `kinds.fld_touch2` | `fldTouch2` | `ship_wake_trail_task` | The ship's wake trail. |
| `kinds.fld_ripple` | `fldRipple` | `field_ripple_task` | Ripples on a surface. |
| `kinds.fld_wave` | `fldWave` | `player_wake_sprites` | Swinging sprites left behind the player on a surface. |

### Triggers

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.eventhook` | `eventhook` | `floor_flag_trigger_task` | Sets a game flag when the player stands on its floor, and re-arms when they step off. |
| `kinds.stormgrd` | `stormgrd` | `ground_trigger_task` | A ground trigger. |

### Lighting and sky

| Kind | Name on the disc | Handler | What it does |
| --- | --- | --- | --- |
| `kinds.fld_colorsky` | `fldColorsky` | `fld_colorsky_dome` | Recolours the sky dome every frame and sets the fog colour. |
| `kinds.fld_colorsky2` | `fldColorsky2` | `fld_colorsky2_dome` | Lights a model from seven sampled colours mixed by camera height. |
| `kinds.fld_sfilter` | `fldSfilter` | `fld_sfilter_task` | A gradient strip along a screen edge that turns with the camera. |
| `kinds.fld_fogch` | `fldFogch` | `fld_fogch_task` | Blends a fog colour and range by region. |
| `kinds.fld_lightch` | `fldLightch` | `fld_lightch_task` | Blends the ambient tint and the main light by region. |
| `kinds.fld_cloud2` | `fldCloud2` | `fld_cloud2_layer` | A flat cloud layer that follows the ship. |
| `kinds.fld_moon2` | `fldMoon2` | `fld_moon2_task` | A moon that rises and fades in as the ship nears its point. |
| `kinds.fld_rain` | `fldRain` | `fld_rain_task` | A rain zone that darkens the screen and flashes lightning. |

### Names with no entry in the table

| Kind | Name on the disc | What it does |
| --- | --- | --- |
| `kinds.goscript` | `goscript` | No entry in the table: runs the default field object task (field_route_default_handler) for keys below 10000, the player stand-in from 10000. The objects the field scripts move about, townspeople among them. |
| `kinds.none` | `` | No name: runs as goscript does. |
| `kinds.commonilink` | `commonilink` | A name starting "comm": spawns nothing (field_record_spawn_object). Data for other objects (link points). |
| `kinds.common_c` | `commonC` | A name starting "comm": spawns nothing. |
| `kinds.common` | `common` | A name starting "comm": spawns nothing. |
| `kinds.motscptuv` | `motscptuv` | No entry in the table (motscpt with uv in its name): runs as goscript does. |
| `kinds.ts900115` | `ts900115` | A title screen object (no entry in the table): runs as goscript does. |
| `kinds.ts900116` | `ts900116` | A title screen object (no entry in the table): runs as goscript does. |
| `kinds.ts900117` | `ts900117` | A title screen object (no entry in the table): runs as goscript does. |
| `kinds.ts900119` | `ts900119` | A title screen object (no entry in the table): runs as goscript does. |
| `kinds.ts900121` | `ts900121` | A title screen object (no entry in the table): runs as goscript does. |

## Named parameters

### `kinds.salenter`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `exit` | int | The key of the record the player comes out at (a salexit in the same file). |

### `kinds.salexit`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `area` | int | The first word of the warp entry pair set on arrival (warp_entry_ids_set), which also becomes the fade layer's target: the area entered. |
| 9 | `area2` | int | The second word of the warp entry pair. |

### `kinds.walluv`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 4 | `blend` | hex | The bit of value 4 draws it as a hard cut-out: only texels of half alpha or more (an alpha test). |
| 8 | `scroll_u` | int | How far its texture coordinates move across the picture each frame: above 0 the picture moves to its left. |
| 9 | `scroll_v` | int | How far its texture coordinates move down the picture each frame: above 0 the picture moves up, below 0 down. |

### `kinds.treasure`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `chest` | int | The chest's number: it shows open while game flag 0x800 + chest is set (read when the list has at least 9 words and chest is below 0x180). |

### `kinds.modlight`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `rate` | int | How fast it moves along its path, in percent (100 when the list is shorter). |

### `kinds.eventhook`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `flag` | hex | The game flag (0x600 to 0x77F) set when the player stands on this object's floor. The list must have exactly 9 words. |

### `kinds.onemotion`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `flag` | hex | The game flag set when the motion has played (-1 none, else 0x600 to 0x77F). |
| 9 | `rate` | int | The motion's rate in percent (100 when the list is shorter). |

### `kinds.roll1`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `axis` | int | Which angle turns: 0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z. Another value does not turn. |
| 9 | `speed` | int | How far it turns each frame, in whole degrees. Read with the axis only when the list has 10 parameters or more. |

### `kinds.smoke1`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 8 | `delay` | int | Frames between particles. |

### `kinds.wall`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 3 | `lifetime` | int | A frame count: when above 0 the object sets its task timer from it. |
| 4 | `blend` | hex | The bit of value 4 draws it as a hard cut-out: only texels of half alpha or more (an alpha test). |

### `kinds.man`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 9 | `walk` | int | How it moves: 0 stands, 1 to 4 walk about (with waits of 20 or 30 frames), 5 and 7, 6 and 8 two other patterns (route_pick_next_state). |
| 11 | `pace` | int | Scales its walking (the state's rate, value_164). |
| 12 | `motion_speed` | int | Its motion speed in percent. |

### `kinds.kagi`

| Index | Name | Type | What it does |
| --- | --- | --- | --- |
| 11 | `height` | int | The height offset it moves toward from its start. |
| 12 | `speed` | int | How far it moves each frame. |

### `kinds.fld_touch`

Written as floats, not yet named: `p0`, `p1`, `p2`, `p3`, `p4`, `p5`, `p6`, `p7`, `p10`, `p11`, `p12`, `p13`, `p14`.
