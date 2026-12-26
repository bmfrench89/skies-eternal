-- events/me362c.lua: the Twin Dragon Pagoda's 1B Lantern Corridor (route 362c, a room of
-- the mod's own: files/field/a362c.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, east           door to 362b
--   4600  the golden doors, west   door to 362d, once 0xD33 is set
--   4601  the storeroom's door, north door to 362e
--   4602  the lantern of spring    lantern 1 of 4
--   4603  the lantern of summer    lantern 2 of 4
--   4604  the lantern of autumn    lantern 3 of 4
--   4605  the lantern of winter    lantern 4 of 4
--   4606  the poem by the door     note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362c"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, -86, 4.5, 0, 90)
    camera_effect1_vector28(26, 20, 0, 0)
  elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, 36, 0, -8, 0)
    camera_effect1_vector28(0, 21, 26, 0)
  else
    route_command_kind1(0, 36, 0, 0, 270)
    camera_effect1_vector28(25, 22, 0, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D33) == 0 then
    object_shown(5015, 0)
    object_shown(5115, 0)
  else
    object_shown(5014, 0)
  end
  if flag(flags.f0D30) == 0 then
    object_shown(5010, 0)
    object_shown(5110, 0)
  end
  if flag(flags.f0D31) == 0 then
    object_shown(5011, 0)
    object_shown(5111, 0)
  end
  if flag(flags.f0D32) == 0 then
    object_shown(5012, 0)
    object_shown(5112, 0)
  end
  if flag(flags.f0D33) == 0 then
    object_shown(5013, 0)
    object_shown(5113, 0)
  end
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    clear(flags.f043F)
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
  warp_request_stage(files.me362b_sct)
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
  if flag(flags.f0D33) == 0 then
    say(text.k4600_shut, 1)
    goto stay
  end
  ask(2, text.k4600, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362d_sct)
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
  warp_request_stage(files.me362e_sct)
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
  if flag(flags.f0D30) == 1 then
    say(text.burns, 1)
    goto stay
  end
  ask(2, text.k4602, 1)
  switch(var.answer, 0, light, 1, stay)
  ::light::
  object_shown(5010, 1)
  object_shown(5110, 1)
  wait(20)
  set(flags.f0D30)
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
  if flag(flags.f0D31) == 1 then
    say(text.burns, 1)
    goto stay
  end
  ask(2, text.k4603, 1)
  switch(var.answer, 0, light, 1, stay)
  ::light::
  object_shown(5011, 1)
  object_shown(5111, 1)
  wait(20)
  if flag(flags.f0D30) == 0 then
    object_shown(5010, 0)
    object_shown(5110, 0)
    clear(flags.f0D30)
    object_shown(5011, 0)
    object_shown(5111, 0)
    clear(flags.f0D31)
    object_shown(5012, 0)
    object_shown(5112, 0)
    clear(flags.f0D32)
    object_shown(5013, 0)
    object_shown(5113, 0)
    clear(flags.f0D33)
    say(text.draught, 1)
    goto stay
  end
  set(flags.f0D31)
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
  if flag(flags.f0D32) == 1 then
    say(text.burns, 1)
    goto stay
  end
  ask(2, text.k4604, 1)
  switch(var.answer, 0, light, 1, stay)
  ::light::
  object_shown(5012, 1)
  object_shown(5112, 1)
  wait(20)
  if flag(flags.f0D31) == 0 then
    object_shown(5010, 0)
    object_shown(5110, 0)
    clear(flags.f0D30)
    object_shown(5011, 0)
    object_shown(5111, 0)
    clear(flags.f0D31)
    object_shown(5012, 0)
    object_shown(5112, 0)
    clear(flags.f0D32)
    object_shown(5013, 0)
    object_shown(5113, 0)
    clear(flags.f0D33)
    say(text.draught, 1)
    goto stay
  end
  set(flags.f0D32)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04605()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D33) == 1 then
    say(text.burns, 1)
    goto stay
  end
  ask(2, text.k4605, 1)
  switch(var.answer, 0, light, 1, stay)
  ::light::
  object_shown(5013, 1)
  object_shown(5113, 1)
  wait(20)
  if flag(flags.f0D32) == 0 then
    object_shown(5010, 0)
    object_shown(5110, 0)
    clear(flags.f0D30)
    object_shown(5011, 0)
    object_shown(5111, 0)
    clear(flags.f0D31)
    object_shown(5012, 0)
    object_shown(5112, 0)
    clear(flags.f0D32)
    object_shown(5013, 0)
    object_shown(5113, 0)
    clear(flags.f0D33)
    say(text.draught, 1)
    goto stay
  end
  set(flags.f0D33)
  object_shown(5015, 1)
  object_shown(5115, 1)
  wait(20)
  object_shown(5014, 0)
  say(text.year, 1)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04606()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.k4606, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
