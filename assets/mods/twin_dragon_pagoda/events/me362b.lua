-- events/me362b.lua: the Twin Dragon Pagoda's 1A Great Gate Hall (route 362b, a room of
-- the mod's own: files/field/a362b.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the great gate, south    door to 362a
--   4600  the gold doors, west     door to 362c
--   4601  the round gate, east     door to 362f
--   4602  the seal door, north     Twin Seal Door (1) to 362i
--   4603  the lantern lift, east   lift to 362y
--   4604  the spring, north-west   spring
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362b"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if var.v15 == 10000 then
    apply_route_snapshot()
    camera_effect1_vector28(0, 23, 27, 0)
  else
    if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, -28, 0, -3, 90)
      camera_effect1_vector28(26, 22, 0, 0)
    elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 118, 1.5, -36, 270)
      camera_effect1_vector28(-26, 22, 6, 0)
    elseif flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 0, 4.5, -60, 0)
      camera_effect1_vector28(0, 21, 27, 0)
    elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 1 then
      route_command_kind1(0, 28, 0, 23, 270)
      camera_effect1_vector28(-26, 22, 0, 0)
    else
      route_command_kind1(0, 0, 0, 52, 180)
      camera_effect1_vector28(0, 23, 27, 0)
    end
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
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
  warp_request_stage(files.me362a_sct)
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
  warp_request_stage(files.me362c_sct)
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
  warp_request_stage(files.me362f_sct)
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
  if flag(flags.f0D08) == 0 then
    if flag(flags.f0D02) == 1 and flag(flags.f0D03) == 1 then
      say(text.k4602_open, 1)
      set(flags.f0D08)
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
  warp_request_stage(files.me362i_sct)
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
  if flag(flags.f0D0B) == 0 then
    say(text.k4603_dark, 1)
    goto stay
  end
  ask(2, text.k4603, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  set(flags.f0D2D)
  warp_request_stage(files.me362y_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  party_restore_hp()
  party_restore_mp()
  say(text.k4604, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
