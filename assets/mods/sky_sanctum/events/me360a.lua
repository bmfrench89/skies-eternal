-- events/me360a.lua: Sky Sanctum's Antechamber (route 360a, a copy of the player's disc
-- room 101b made by files/field/*.from). The mod's own script, in place of the copied
-- room's: only the entries below do anything here.
--
-- The copied room is a ship's hold of two decks joined by doors whose collision the
-- disc's script switches by story flags. The Antechamber is its lower deck alone (x -96
-- to 32, z -176 to -32), where the room's own entry puts the player:
--
--   4101  the door in the north wall   on to the Sanctum Core, or out to the world map
--   4113  the chest at (-40, -125)     the Ancient Reliquary: a Sacri Crystal (item 240,
--                                      the original's) and 1000 gold, once
--
-- The original's start, (23.5, 64, 146.5), is on the upper deck, which the room's entry
-- does not set up: the player could not move there.
--
-- Flags: 0xC01 the room has faded in since it loaded (shared with the Core, which
-- clears it as it starts); 0xC03 the welcome was shown; 0xC04 the Reliquary was opened.
local text = require "text/me360a"

date(2026, 12, 17, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  route_command_kind1(0, -64, 16, -86, 0)
  camera_effect1_vector28(-43, 23, 23, 0)
  clear(flags.f0C01)
  return
end

function loop()
  if flag(flags.f0C01) == 0 then
    select_ship_map(9000)
    fn_8020170C(30)
    set(flags.f0C01)
    if flag(flags.f0C03) == 0 then
      wait(15)
      say(text.welcome, 1)
      set(flags.f0C03)
    end
    clear(flags.f043F)
  end
  return
end

function M04113()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0C04) == 0 then
    add_item(240)
    var.gold = var.gold + 1000
    set(flags.f0C04)
    say(text.reliquary_found, 1)
  else
    say(text.reliquary_empty, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04101()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(3, text.door, 1)
  switch(var.answer, 0, to_core, 1, to_sky, 2, stay)
  ::to_core::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360b_sct)
  goto done
  ::to_sky::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me099a_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
