-- events/me362y.lua: the Twin Dragon Pagoda's 3G Moon Font (route 362y, a room of
-- the mod's own: files/field/a362y.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the Dragon Gate, south   door to 362s
--   4600  the lantern lift, east   lift to 362b
--   4601  the last stair, north    door to 362z
--   4602  the moon's font          font
--   4603  the lift's winch         note
--   4604  the opening in the roof  note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362y"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, 21, 0, 6, 270)
    camera_effect1_vector28(26, 22, 0, 0)
  elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, -4, 0, -26, 90)
    camera_effect1_vector28(-26, 22, 0, 0)
  else
    route_command_kind1(0, 0, 0, 18, 180)
    camera_effect1_vector28(0, 22, 25, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D0C) == 1 then
    object_shown(5005, 0)
  end
  object_shown(5019, 0)
  clear(flags.f0D3D)
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    if flag(flags.f0D0B) == 0 then
      wait(15)
      say(text.entry, 1)
      set(flags.f0D0B)
    end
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
  set(flags.f0D2E)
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
  if flag(flags.f0D0B) == 0 then
    say(text.k4600_dark, 1)
    goto stay
  end
  ask(2, text.k4600, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  set(flags.f0D2F)
  warp_request_stage(files.me362b_sct)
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
  warp_request_stage(files.me362z_sct)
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
  party_restore_hp()
  party_restore_mp()
  say(text.k4602, 1)
  byte.b44 = 45
  route_transition_wait()
  create_event_object(var.v10)
  clear(flags.f043F)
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
  if flag(flags.f0D0C) == 0 then
    say(text.k4604, 1)
  else
    say(text.k4604_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
