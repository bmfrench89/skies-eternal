-- events/me362w.lua: the Twin Dragon Pagoda's 3E Rain Garden (route 362w, a room of
-- the mod's own: files/field/a362w.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, west           door to 362s
--   4600  the shrine's doors, east door to 362x
--   4601  the first pool's edge    note
--   4602  the upper pool's wheel   empties pool 1 of 3
--   4603  the middle pool's wheel  empties pool 2 of 3
--   4604  the lowest pool's wheel  empties pool 3 of 3
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362w"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 then
    set(flags.f0D3A)
    set(flags.f0D3B)
    set(flags.f0D3C)
  end
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, 65, 0, 2, 270)
    camera_effect1_vector28(24, 22, 0, 0)
  else
    route_command_kind1(0, -65, 0, 2, 90)
    camera_effect1_vector28(-24, 22, 0, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D3C) == 1 then
    object_shown(5007, 0)
    object_shown(5018, 0)
    object_shown(5013, 0)
  end
  object_shown(5010, 0)
  if flag(flags.f0D3C) == 0 then
    collision_select_entry(5014, -1)
  else
    collision_select_entry(5015, -1)
  end
  if flag(flags.f0D3B) == 1 then
    object_shown(5006, 0)
    object_shown(5017, 0)
    object_shown(5012, 0)
  end
  object_shown(5009, 0)
  if flag(flags.f0D3A) == 1 then
    object_shown(5005, 0)
    object_shown(5016, 0)
    object_shown(5011, 0)
  end
  object_shown(5008, 0)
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
  ask(2, text.k4600, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362x_sct)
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
  if flag(flags.f0D3C) == 0 then
    say(text.k4601, 1)
  else
    say(text.k4601_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D3C) == 1 then
    say(text.dry, 1)
    goto stay
  end
  ask(2, text.k4602, 1)
  switch(var.answer, 0, turn, 1, stay)
  ::turn::
  wait(15)
  if flag(flags.f0D3B) == 0 then
    say(text.full, 1)
    goto stay
  end
  object_shown(5013, 0)
  object_shown(5018, 0)
  object_shown(5007, 0)
  object_shown(5010, 1)
  wait(25)
  object_shown(5010, 0)
  set(flags.f0D3C)
  collision_select_entry(5015, -1)
  collision_select_entry(5014, 0)
  say(text.k4602_dry, 1)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D3B) == 1 then
    say(text.dry, 1)
    goto stay
  end
  ask(2, text.k4603, 1)
  switch(var.answer, 0, turn, 1, stay)
  ::turn::
  wait(15)
  if flag(flags.f0D3A) == 0 then
    say(text.full, 1)
    goto stay
  end
  object_shown(5012, 0)
  object_shown(5017, 0)
  object_shown(5006, 0)
  object_shown(5009, 1)
  wait(25)
  object_shown(5009, 0)
  set(flags.f0D3B)
  say(text.k4603_dry, 1)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D3A) == 1 then
    say(text.dry, 1)
    goto stay
  end
  ask(2, text.k4604, 1)
  switch(var.answer, 0, turn, 1, stay)
  ::turn::
  wait(15)
  object_shown(5011, 0)
  object_shown(5016, 0)
  object_shown(5005, 0)
  object_shown(5008, 1)
  wait(25)
  object_shown(5008, 0)
  set(flags.f0D3A)
  say(text.k4604_dry, 1)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
