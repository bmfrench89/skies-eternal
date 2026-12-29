-- events/me363a.lua: the deck of the Long Night (route 363a, a room of the mod's own: files/field/a363a.mld). Written by
-- tools/mods/crewless_ship/gen_towns.py (gen_finale.py): edit that and run it again. The flags are listed there.
--
--   4001  the plank          the way back, which nobody takes
--   4000  his cabin's door   heals, and saves
--   4790  the captain        the duel
local text = require "text/me363a"

date(2026, 12, 28, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  dispatch_prefixed(files.M5280000)     -- the Great Silver Shrine's quiet sounds, and no music
  release_playback()
  if flag(flags.f0C5E) == 1 or flag(flags.f0C53) == 1 then
    route_command_kind1(0, 0, 0, -66, 180)
  else
    route_command_kind1(0, 0, 0, 153, 180)
  end
  camera_effect1_vector28(0, 23, 27, 0)
  if flag(flags.f0C53) == 0 then
    object_shown(5001, 0)
    object_shown(5002, 0)
    object_shown(5003, 0)
    object_shown(5004, 0)
    object_shown(5005, 0)
    object_shown(5006, 0)
    object_shown(5011, 0)
    object_shown(5012, 0)
    object_shown(5013, 0)
    object_shown(5014, 0)
    object_shown(5015, 0)
    object_shown(5016, 0)
  end
  clear(flags.f07F0)
  return
end

function loop()
  if flag(flags.f07F0) == 0 then
    set(flags.f07F0)
    request_file_wait(files.a363acm_mld)
    if flag(flags.f0C53) == 0 then
      object_shown(3790, 0)
      object_shown(4790, 0)
      boarding()
    elseif flag(flags.f0C5E) == 1 and var.v15 == 10000 then
      clear(flags.f0C5E)
      going_home()
    else
      clear(flags.f0C5E)
      object_shown(3790, 2)        -- from every floor: the deck's own list does not know him
      object_shown(4790, 2)
      fn_8020170C(30)
      wait(30)
    end
    clear(flags.f043F)
  end
  return
end

-- The six lanterns light themselves, one after the other, and he is there.
function boarding()
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  fn_8020170C(30)
  wait(40)
  say(text.board1, 1)
  camera_pose_from_live()
  camera_path_targets({{0, 16.6, -78.4, 0, 28.6, -150.4, 1}})
  say(text.board2, 1)
  wait(20)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5001, 1)
  object_shown(5011, 1)
  wait(26)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5002, 1)
  object_shown(5012, 1)
  wait(23)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5003, 1)
  object_shown(5013, 1)
  wait(20)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5004, 1)
  object_shown(5014, 1)
  wait(17)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5005, 1)
  object_shown(5015, 1)
  wait(14)
  go.sound_effect_priority(0, 5, 7, 1)
  object_shown(5006, 1)
  object_shown(5016, 1)
  wait(11)
  wait(20)
  say(text.board3, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(var.v10, 0, 0, -66, 0, 180, 0, none)
  object_shown(3790, 2)
  create_slot_object(3790)
  wait(1)
  create_objects_tag1e(0, 3790)
  camera_path_targets({{-48, 26, -30, 2, 13, -88, 1}})
  fn_8020170C(15)
  wait(20)
  create_objects_tag1d(60, 3790)
  wait(20)
  camera_path_targets({{20, 17, -52, 0, 18, -98, 1}})
  say(text.comes1, 1)
  say(text.comes2, 1)
  camera_path_targets({{-48, 26, -30, 2, 13, -88, 1}})
  say(text.comes3, 1)
  camera_path_targets({{20, 17, -52, 0, 18, -98, 1}})
  say(text.comes4, 1)
  camera_effect_end(1)
  object_shown(4790, 2)
  create_event_object(3790)
  create_event_object(var.v10)
  set(flags.f0C53)
  return
end

function M04790()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.ready, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0C5E)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, 262, 201, 3)
  goto done
  ::stay::
  say(text.not_yet, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M03790()
  M04790()
  return
end

-- The duel is won.
function going_home()
  create_slot_object(var.v10)
  object_shown(3790, 2)
  create_slot_object(3790)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  post_type6_tag12(3790, 1, none, 1)
  camera_pose_from_live()
  camera_path_targets({{20, 17, -52, 0, 18, -98, 1}})
  fn_8020170C(30)
  wait(40)
  say(text.won1, 1)
  post_type6_tag12(3790, 0, none, 1)
  say(text.won2, 1)
  camera_path_targets({{-48, 26, -30, 2, 13, -88, 1}})
  say(text.won3, 1)
  camera_path_targets({{20, 17, -52, 0, 18, -98, 1}})
  say(text.won4, 1)
  say(text.won5, 1)
  camera_path_targets({{-48, 26, -30, 2, 13, -88, 1}})
  create_objects_tag1e(60, 3790)
  object_shown(3790, 0)
  say(text.won6, 1)
  camera_path_targets({{0, 16.6, -78.4, 0, 28.6, -150.4, 1}})
  say(text.won7, 1)
  add_item(229)
  say(text.prize, 1)
  set(flags.f0C52)
  fade_to_black(60)
  wait(60)
  camera_effect_end(1)
  create_event_object(3790)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me004a_sct)
  return
end

-- His cabin: as a disc save point does, the party is healed, the scene's place is the save's, and the save screen opens.
function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  party_restore_hp()
  party_restore_mp()
  say(text.cabin, 1)
  byte.b44 = 45
  route_transition_wait()
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04001()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.plank, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
