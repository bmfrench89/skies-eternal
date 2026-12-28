-- events/me362s.lua: the Twin Dragon Pagoda's 3B Hall of a Thousand Pillars (route 362s, a room of
-- the mod's own: files/field/a362s.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the great doors, south   door to 362r
--   4600  the gate with the gold lamps, west door to 362t
--   4601  the gate with the pale lamps, east door to 362w
--   4602  the Dragon Gate, north   Dragon Gate (3) to 362y
--   4603  the sign by the doors    note
--   4604  the scorched pillar      note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362s"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if var.v15 == 10000 then
    apply_route_snapshot()
    camera_effect1_vector28(0, 22, 26, 0)
  else
    if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, -55, 0, 0, 90)
      camera_effect1_vector28(-26, 22, 0, 0)
    elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 55, 0, 0, 270)
      camera_effect1_vector28(26, 22, 0, 0)
    elseif flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 0, 0, -55, 0)
      camera_effect1_vector28(0, 22, -26, 0)
    else
      route_command_kind1(0, 0, 0, 55, 180)
      camera_effect1_vector28(0, 22, 26, 0)
    end
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  object_shown(5019, 0)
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
  if flag(flags.f0D0C) == 0 and flag(flags.f0D3D) == 0 then
    set(flags.f0D3D)
    go.later(70, function() object_shown(5019, 1) end)
    go.later(74, function() object_shown(5019, 0) end)
    go.later(84, function() object_shown(5019, 1) end)
    go.later(92, function() object_shown(5019, 0) end)
    go.later(210, function() clear(flags.f0D3D) end)
  end
  return
end

-- The music: the dungeon theme Mt. Kazai's halls play (M0250), and the Great Silver
-- Shrine's sounds (M5280000), as Smugglers' Hollow does.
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
  warp_request_stage(files.me362r_sct)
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
  warp_request_stage(files.me362t_sct)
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
  ask(2, text.k4601, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362w_sct)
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
  if flag(flags.f0D0A) == 0 then
    if flag(flags.f0D06) == 1 and flag(flags.f0D07) == 1 then
      say(text.k4602_open, 1)
      set(flags.f0D0A)
    else
      say(text.k4602_shut, 1)
      goto stay
    end
  end
  ask(2, text.k4602, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362y_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.k4603, 1)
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
