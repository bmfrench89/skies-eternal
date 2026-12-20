-- events/me360b.lua: Sky Sanctum's Sanctum Core (route 360b, a copy of the player's disc
-- room 028f made by files/field/*.from). The mod's own script: docs/modding/field-scripts.md,
-- "Field scripts in a mod". The room's door and its five things to look at keep their
-- keys (4000, 4600 to 4604) and get the Core's parts:
--
--   4000  the door                 back to the Antechamber (me360a)
--   4600  the map on the wall      the conduit up to the Aether Pinnacle (me360c), sealed
--                                  until the Warden falls
--   4601  the book                 a tome about the Warden
--   4602  the window               the Boss Altar: the Aether Warden (enemies.lua)
--   4603  the work on the stand    the Restoration Crystal: HP and MP back
--   4604  the model                a star chart, and the stair down to the Six-Moon Ring
--                                  (me360d), the arena
--
-- As in the original mod, whose crystal, exit and Pinnacle portal stood at 4603, 4000 and
-- 4600's places.
--
-- Flags (none of the disc's scripts use 0xC00 to 0xDFF):
--   0xC00  the welcome was shown     0xC01  the room has faded in since it loaded
--   0xC02  the Aether Warden fell   0xC05  its battle was asked for
--
-- var.v15 is 10000 when the room loads back from a battle, as in the disc's scripts.
local text = require "text/me360b"

date(2026, 12, 17, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  route_command_kind1(0, -16, -1, 19, 120)
  camera_effect5(12, 26, 41.3, none, none, none, 0)
  clear(flags.f0C01)
  return
end

function loop()
  if flag(flags.f0C01) == 0 then
    fn_8020170C(30)
    set(flags.f0C01)
    if flag(flags.f0C00) == 0 then
      wait(15)
      say(text.welcome, 1)
      set(flags.f0C00)
    end
    if var.v15 == 10000 and flag(flags.f0C05) == 1 then
      -- back from the Warden's battle, and not on the game over screen: it fell
      clear(flags.f0C05)
      set(flags.f0C02)
      say(text.victory, 1)
    end
    clear(flags.f043F)
  end
  return
end

function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.leave, 1)
  switch(var.answer, 0, go_back, 1, stay)
  ::go_back::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360a_sct)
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
  if flag(flags.f0C02) == 0 then
    say(text.conduit_sealed, 1)
    goto stay
  end
  ask(2, text.conduit_open, 1)
  switch(var.answer, 0, climb, 1, stay)
  ::climb::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360c_sct)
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
  say(text.tome, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0C02) == 0 then
    say(text.warden, 1)
  else
    ask(2, text.rematch, 1)
    switch(var.answer, 0, fight, 1, step_back)
  end
  ::fight::
  set(flags.f0C05)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, 250, 74, 3)
  goto done
  ::step_back::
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
  party_restore_hp()
  party_restore_mp()
  say(text.crystal, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.chart, unset)
  ask(2, text.ring, 1)
  switch(var.answer, 0, go_down, 1, stay)
  ::go_down::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360d_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
