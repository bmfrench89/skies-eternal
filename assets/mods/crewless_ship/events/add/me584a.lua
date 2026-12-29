-- events/add/me584a.lua: the battle with the Long Night, a copy of the disc's 573a with our words, our turns
-- in the fog and our end. Written by tools/mods/crewless_ship/gen_towns.py (gen_finale.py): edit that and run it again.

function around.init()
  init_disc()
  byte.b240 = 0                                 -- which way she goes in the fog: 0 close by, 1 far ahead
  byte.b241 = 0                                 -- her lanterns burn
  return
end

function around._MES_START()
  say(text.ghost_hail1, 1)
  say(text.ghost_hail2, 1)
  say(text.ghost_hail3, 1)
  return
end

function around._TURN_CHK()
  if byte.b241 == 0 and byte.b262 <= 50 and byte.b262 > 0 and byte.b128 > 0 then
    byte.b241 = 1
    say(text.ghost_half, 1)
  end
  _TURN_CHK_disc()
  return
end

-- As she turns away
function around._MES_TURN2A()
  in_the_fog()
  return
end

function around._MES_TURN4()
  in_the_fog()
  return
end

function in_the_fog()
  if byte.b240 == 0 then
    say(text.fog_near, 1)
  else
    say(text.fog_far, 1)
  end
  return
end

function around._EV_TURN2()
  fog_turn()
  return
end

function around._EV_TURN4()
  fog_turn()
  return
end

-- Whoever listens to the bell comes out behind her, and whoever does not has her behind.
function fog_turn()
  _EV_SENKAI()
  refresh_party_row()
  ask(2, text.fog_ask, unset)
  ship_party_menu_drop_list()
  if var.answer == byte.b240 then
    if byte.b240 == 0 then
      say(text.near_right, 1)
    else
      say(text.far_right, 1)
    end
    tunagi1()
    byte.b130 = 2
  else
    tunagi0()
    if byte.b240 == 0 then
      say(text.near_wrong, 1)
    else
      say(text.far_wrong, 1)
    end
    tunagi1()
    byte.b130 = 4
  end
  byte.b240 = 1 - byte.b240
  _SET_PATH()
  return
end

-- She is not sunk: her guns fall silent, and the party goes over.
function around.win()
  ship_scene_controller_clear_flag()
  create_slot_object(var.v10)
  create_slot_object(9000)
  post_object_tag04(var.v10, 70, 0, 20, 0, 0, 0, none)
  post_object_tag04(9000, 200, 0, 0, 0, 0, 0, none)
  camera_pose_from_live()
  camera_set_pose(228, 40, -119, 346.38, 144.87, 0)
  wait(2)
  fn_8020170C(20)
  wait(40)
  say(text.ghost_still, 1)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  create_event_object(9000)
  return
end

function around.co573a()
  ship_route_warp_to_name(files.me363a_sct)
  return
end

function around._LOSE()
  fade_to_black(5)
  ship_clock_pause()
  lose()
  cont()
  if var.answer == 0 then
    ship_route_warp_start(files.me584a_sct)
  else
    warp_request_stage(files.me090a_sct)
  end
  return
end
