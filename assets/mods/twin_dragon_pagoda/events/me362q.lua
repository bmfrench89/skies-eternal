-- events/me362q.lua: the Twin Dragon Pagoda's 2G Stair Hall (route 362q, a room of
-- the mod's own: files/field/a362q.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the seal door, west      door to 362m
--   4600  the seal door, east      door to 362p
--   4601  the stair up, north      door to 362r
--   4602  the wind chimes          note
--   4603  the carving under the landing note
--   4604  the pale lantern         note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362q"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if var.v15 == 10000 then
    apply_route_snapshot()
    camera_effect1_vector28(-26, 22, 0, 0)
  else
    if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 35, 0, 16, 270)
      camera_effect1_vector28(26, 22, 0, 0)
    elseif flag(flags.f0D2D) == 0 and flag(flags.f0D2E) == 1 and flag(flags.f0D2F) == 0 then
      route_command_kind1(0, 0, 13.5, -26.5, 90)
      camera_effect1_vector28(-26, 21, 6, 0)
    else
      route_command_kind1(0, -35, 0, 16, 90)
      camera_effect1_vector28(-26, 22, 0, 0)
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
  warp_request_stage(files.me362m_sct)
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
  set(flags.f0D2D)
  warp_request_stage(files.me362p_sct)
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
  warp_request_stage(files.me362r_sct)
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
  say(text.k4602, 1)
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
  say(text.k4604, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
