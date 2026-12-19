-- events/add/me099.lua: Smugglers' Hollow's way in, added to the world map's scripts (me099a
-- to me099q): docs/modding/field-scripts.md, "Adding to a disc script". Landing at Pirate
-- Isle asks whether to land or search the cove beneath it, until the Corsair's Fang has been
-- taken from the hollow (flag 0xC20); after that the island's own landing plays at once.
-- around.M04000 wraps the island's landing only in the world-map phases that have it; the
-- disc's own landing stays as M04000_disc. The way in is all in that one function, because
-- only inside it does M04000_disc name the landing it wraps. around.init, below, is the way
-- back out.
function around.M04000()
  available(flag(flags.f043F) == 0)
  switch(flag(flags.f0C20), 1, island, default, question)
  ::question::
  set(flags.f043F)
  set(flags.f044F)
  set(flags.f0451)
  flight_panels_hide(0)
  ask(2, text.hollow_landing, 1)
  flight_panels_show(1)
  clear(flags.f0451)
  clear(flags.f044F)
  switch(var.answer, 0, landing, 1, hollow)
  ::landing::
  clear(flags.f043F)
  ::island::
  M04000_disc()
  goto done
  ::hollow::
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 0, none, 1)
  go.convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  warp_request_stage(files.me361a_sct)
  ::done::
  return
end

-- The way out. Leaving a room sets the scripts' variable 15 to its route and letter (3610
-- for the hollow), and the world map's start places the ship by it; it does not know
-- 3610, so the ship would start at the phase's default spot. As 10000 (the value a battle
-- leaves) the start puts the ship back where it stood when it last left the world map,
-- which for the hollow is beside Pirate Isle, where the player searched the cove.
function around.init()
  if var.v15 == 3610 then
    var.v15 = 10000
  end
  init_disc()
  return
end
