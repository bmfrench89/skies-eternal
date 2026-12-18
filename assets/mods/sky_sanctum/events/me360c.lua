-- events/me360c.lua: Sky Sanctum's Aether Pinnacle (route 360c, a copy of the player's disc
-- room 028g made by files/field/*.from). The original mod built this room from a mesh of
-- its own; this port reuses a Great Silver Shrine room instead. The room's door and two
-- things to look at keep their keys and get the Pinnacle's parts:
--
--   4000  the door      back down to the Sanctum Core (me360b)
--   4600  the window    the Aether Monolith: HP and MP back, and the Warden's blessing once
--   4601  the bed       the Astral Trial Conduit: the Astral Sovereign and its four Prism
--                       Cores, story battle row 251 (enemies.lua)
--
-- Flags (none of the disc's scripts use 0xC00 to 0xDFF):
--   0xC01  the room has faded in since it loaded (each room clears it as it starts)
--   0xC06  the welcome was shown     0xC07  the Monolith's blessing was given
--   0xC08  the trial's battle was asked for     0xC09  the Astral Trial was won
--
-- var.v15 is 10000 when the room loads back from a battle, as in the disc's scripts.
local text = require "text/me360c"

date(2026, 12, 18, 0)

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
    if flag(flags.f0C06) == 0 then
      wait(15)
      say(text.welcome, 1)
      set(flags.f0C06)
    end
    if var.v15 == 10000 and flag(flags.f0C08) == 1 then
      -- back from the trial's battle, and not on the game over screen: it was won
      clear(flags.f0C08)
      set(flags.f0C09)
      say(text.trial_won, 1)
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
  switch(var.answer, 0, go_down, 1, stay)
  ::go_down::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360b_sct)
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
  party_restore_hp()
  party_restore_mp()
  if flag(flags.f0C07) == 0 then
    add_item(240)
    set(flags.f0C07)
    say(text.blessing, 1)
  else
    say(text.monolith, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04601()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0C09) == 0 then
    ask(2, text.trial, 1)
  else
    ask(2, text.trial_again, 1)
  end
  switch(var.answer, 0, begin, 1, step_back)
  ::begin::
  set(flags.f0C08)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, 251, 74, 3)
  goto done
  ::step_back::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
