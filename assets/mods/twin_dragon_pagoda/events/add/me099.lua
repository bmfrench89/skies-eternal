-- events/add/me099.lua: the Twin Dragon Pagoda's way in, added to the world map's scripts
-- (me099a to me099q): docs/modding/field-scripts.md, "Adding to a disc script". The pagoda's
-- rock is an island of the mod's own above Yafutoma (islands.lua), and M04362 is what its
-- landing runs. Only a ship that may fly above the high clouds gets there: classes 10 and up
-- (script byte 6; the phases k, l and n to q have the pass bit 0x10).
function M04362()
  available(flag(flags.f043F) == 0)
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 0, none, 1)
  go.convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  warp_request_stage(files.me362a_sct)
  return
end

-- A word about it, the first time such a ship lands at Yafutoma (flag 0xD3E). around.M04035
-- wraps the landing only in the phases that have it (i to l and o to q); the disc's own
-- landing stays as M04035_disc.
function around.M04035()
  if byte.b6 >= 10 and flag(flags.f0D3E) == 0 then
    set(flags.f0D3E)
    set(flags.f043F)
    set(flags.f044F)
    set(flags.f0451)
    flight_panels_hide(0)
    say(text.pagoda_sighted, 1)
    flight_panels_show(1)
    clear(flags.f0451)
    clear(flags.f044F)
    clear(flags.f043F)
  end
  M04035_disc()
  return
end

-- The way out. Leaving the dock sets the scripts' variable 15 to its route and letter
-- (3620), which the world map's start does not know; as 10000 (the value a battle leaves)
-- the start puts the ship back where it stood when it last left the world map, beside the
-- pagoda's landing.
function around.init()
  if var.v15 == 3620 then
    var.v15 = 10000
  end
  init_disc()
  return
end
