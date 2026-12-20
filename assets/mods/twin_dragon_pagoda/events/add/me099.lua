-- events/add/me099.lua: the Twin Dragon Pagoda's way in, added to the world map's scripts
-- (me099a to me099q): docs/modding/field-scripts.md, "Adding to a disc script". Until the
-- pagoda has an island of its own (docs/twin-dragon-pagoda.md, slice 8), landing at Yafutoma
-- asks where to go, once the Delphinus can fly above the high clouds: ship classes 10 and up
-- (script byte 6; classes k, l and n to q have the pass bit 0x10, and Yafutoma's landing is
-- in phases i to l and o to q). around.M04035 wraps the landing only in the phases that have
-- it; the disc's own landing stays as M04035_disc.
function around.M04035()
  if byte.b6 < 10 then
    M04035_disc()
    goto done
  end
  set(flags.f043F)
  set(flags.f044F)
  set(flags.f0451)
  flight_panels_hide(0)
  ask(2, text.pagoda_landing, 1)
  flight_panels_show(1)
  clear(flags.f0451)
  clear(flags.f044F)
  switch(var.answer, 0, yafutoma, 1, pagoda)
  ::yafutoma::
  clear(flags.f043F)
  M04035_disc()
  goto done
  ::pagoda::
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 0, none, 1)
  go.convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  warp_request_stage(files.me362a_sct)
  ::done::
  return
end

-- The way out. Leaving the dock sets the scripts' variable 15 to its route and letter
-- (3620), which the world map's start does not know; as 10000 (the value a battle leaves)
-- the start puts the ship back where it stood when it last left the world map, beside
-- Yafutoma.
function around.init()
  if var.v15 == 3620 then
    var.v15 = 10000
  end
  init_disc()
  return
end
