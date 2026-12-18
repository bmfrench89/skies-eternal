-- events/me360b.lua: Sky Sanctum's Sanctum Core (route 360b, a copy of room 028f made from
-- your disc at start-up: files/field/a360b.mld.from). Written for this mod, not converted.
-- The mod's own story flags are 0xC00 and up, which no script on the disc uses:
--   0C00  the Sanctum Core's welcome was shown
--   0C01  this visit has faded in (cleared on each entry)
-- 043F is the game's scene lock: set while the script runs a scene, cleared to hand back
-- control (the disc's rooms set it in init).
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
    fn_8020170C(30) -- fade in from black (the counterpart of fade_to_black)
    set(flags.f0C01)
    if flag(flags.f0C00) == 0 then
      wait(15)
      say(text.welcome, none)
      set(flags.f0C00)
    end
    clear(flags.f043F)
  end
  return
end
