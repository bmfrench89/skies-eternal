-- events/me362t.lua: the Twin Dragon Pagoda's 3C Lightning Bridge (route 362t, a room of
-- the mod's own: files/field/a362t.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, east           door to 362s
--   4600  the golden doors, west   door to 362u
--   4601  the sign at the bridge   note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362t"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, -78, 0, 0, 90)
    camera_effect1_vector28(-25, 22, 0, 0)
  else
    route_command_kind1(0, 78, 0, 0, 270)
    camera_effect1_vector28(25, 22, 0, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  object_shown(5005, 0)
  object_shown(5006, 0)
  object_shown(5007, 0)
  object_shown(5008, 0)
  object_shown(5009, 0)
  object_shown(5010, 0)
  clear(flags.f0D3D)
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    clear(flags.f043F)
  end
  if flag(flags.f0D2B) == 0 and flag(flags.f0D3D) == 0 then
    set(flags.f0D3D)
    go.later(6, function() object_shown(5008, 1) end)
    go.later(32, function() object_shown(5009, 1) end)
    go.later(34, function() object_shown(5008, 0) end)
    go.later(34, function() object_shown(5005, 1) end)
    go.later(34, function() player_push(3.2, 0, 26, -12, 54, 12, 10) end)
    go.later(42, function() object_shown(5005, 0) end)
    go.later(58, function() object_shown(5010, 1) end)
    go.later(60, function() object_shown(5009, 0) end)
    go.later(60, function() object_shown(5006, 1) end)
    go.later(60, function() player_push(3.2, 0, -14, -12, 14, 12, 10) end)
    go.later(68, function() object_shown(5006, 0) end)
    go.later(86, function() object_shown(5010, 0) end)
    go.later(86, function() object_shown(5007, 1) end)
    go.later(86, function() player_push(3.2, 0, -54, -12, -26, 12, 10) end)
    go.later(94, function() object_shown(5007, 0) end)
    go.later(96, function() clear(flags.f0D3D) end)
  end
  return
end

-- The music: the dungeon theme Mt. Kazai's halls play (M0250), with the copied room's own
-- sounds (M5280000, the Great Silver Shrine's), as Smugglers' Hollow does.
function pagoda_music()
  dispatch_prefixed(files.M0250)
  dispatch_prefixed(files.M5280000)
  release_playback()
  music_request(2, 0, 30)
  return
end

function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.k4000, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  set(flags.f0D2D)
  warp_request_stage(files.me362s_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04600()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.k4600, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362u_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04601()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D2B) == 0 then
    say(text.k4601, 1)
  else
    say(text.k4601_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
