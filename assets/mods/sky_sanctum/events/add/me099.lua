-- events/add/me099.lua: Sky Sanctum's way in, added to the world map's scripts (me099a to
-- me099q): docs/modding/field-scripts.md, "Adding to a disc script". The original mod put
-- its spire beside Sailors' Island; here, landing at Sailors' Island asks where to go.
-- around.M04002 wraps the island's landing only in the world-map phases that have it; the
-- disc's own landing stays as M04002_disc.
function around.M04002()
  available(flag(flags.f043F) == 0)
  set(flags.f043F)
  set(flags.f044F)
  set(flags.f0451)
  flight_panels_hide(0)
  ask(2, text.sanctum_landing, 1)
  flight_panels_show(1)
  clear(flags.f0451)
  clear(flags.f044F)
  switch(var.answer, 0, sailors, 1, sanctum)
  ::sailors::
  clear(flags.f043F)
  M04002_disc()
  goto done
  ::sanctum::
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 0, none, 1)
  go.convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  warp_request_stage(files.me360a_sct)
  ::done::
  return
end

-- The way out. Leaving the Antechamber sets the scripts' variable 15 to its route and
-- letter (3600), and the world map's start places the ship by it; it does not know 3600,
-- so the ship would start at the phase's default spot. As 10000 (the value a battle
-- leaves) the start puts the ship back where it stood when it last left the world map,
-- beside Sailors' Island. A save made in the Sanctum keeps that spot too: a save holds the
-- ship's last pose on the world map.
function around.init()
  if var.v15 == 3600 then
    var.v15 = 10000
  end
  init_disc()
  return
end
