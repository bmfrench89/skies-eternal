-- The harness's stand-in for the world map's script: puts the ship at its start, and Yafutoma's landing.
function init()
  set_warp_entry_ids(1, 2)
  set(flags.f0D80)
  clear(flags.f0D81)
  fade_layer_level(1)
  fade_layer_enabled(1)
  if var.v15 == 10000 then
    apply_route_snapshot()
  else
    route_command_kind1(0, -5000, 60, 1180, 180)
  end
  camera_effect13(2, 0)
  return
end

function loop()
  if flag(flags.f0D81) == 0 then
    set(flags.f0D81)
    fn_8020170C(30)
  end
  wait(1)
  return
end

function M04035()
  set(flags.f043F)
  wait(60)
  clear(flags.f043F)
  return
end
