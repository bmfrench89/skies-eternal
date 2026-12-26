-- events/me362k.lua: the Twin Dragon Pagoda's 2B Outer Gallery (route 362k, a room of
-- the mod's own: files/field/a362k.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, east           door to 362j
--   4600  the drum tower's door, north door to 362m
--   4601  the rope bridge, west    door to 362l, once 0xD39 is set
--   4602  the first screen         note
--   4603  the wind chimes          note
--   4604  the crows on the rail    note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362k"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, -52, 0, 24, 90)
    camera_effect1_vector28(-26, 22, 0, 0)
  elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, -52, 0, -100, 0)
    camera_effect1_vector28(0, 22, -26, 0)
  else
    route_command_kind1(0, 20, 0, 24, 270)
    camera_effect1_vector28(26, 22, 0, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D39) == 0 then
    object_shown(5017, 0)
  else
    object_shown(5016, 0)
  end
  object_shown(5018, 0)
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
  if flag(flags.f0D39) == 0 and flag(flags.f0D3D) == 0 then
    set(flags.f0D3D)
    go.later(44, function() object_shown(5018, 1) end)
    go.later(54, function() player_push(0, 1.6, -66, -112, -50, 8, 44) end)
    go.later(54, function() player_push(0, 1.6, -50, -112, -36, -82, 44) end)
    go.later(54, function() player_push(0, 1.6, -50, -68, -36, -50, 44) end)
    go.later(54, function() player_push(0, 1.6, -50, -36, -36, -18, 44) end)
    go.later(54, function() player_push(0, 1.6, -50, -4, -36, 8, 44) end)
    go.later(98, function() object_shown(5018, 0) end)
    go.later(98, function() clear(flags.f0D3D) end)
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
  warp_request_stage(files.me362j_sct)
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
  warp_request_stage(files.me362m_sct)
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
  if flag(flags.f0D39) == 0 then
    say(text.k4601_shut, 1)
    goto stay
  end
  ask(2, text.k4601, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362l_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D39) == 0 then
    say(text.k4602, 1)
  else
    say(text.k4602_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D39) == 0 then
    say(text.k4603, 1)
  else
    say(text.k4603_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.k4604, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
