-- ships/r584a.lua: what the Long Night does in her battle, a turn of four rounds for each of the five paths that
-- events/add/me584a.lua takes. Written by tools/mods/crewless_ship/gen_towns.py (gen_finale.py), with the rule file it
-- belongs to: the port finds it by that file's fingerprint.
--
-- Below half her hull she burns in her lanterns' colors: a spell of another one each time.
local lights = { 24, 21, 27, 33 } -- Pyres, Wevles, Crystales, Electres
local n = 0

local function burns(play)
  return function(self)
    if self.hull_at_most(50) then
      n = n % #lights + 1
      return magic(lights[n])
    end
    return play
  end
end

ship_ai {
  source = { program = 0x2CA97C1D182D1037 },
  turns = {
    { guard(), focus(), cannon(0), focus() },                -- the first turn: she looks at you
    { cannon(0), cannon(0), focus(), cannon(0) },
    { focus(), guard(), focus(), guard() },                  -- you are behind her: her guns do not reach
    { cannon(0), burns(cannon(0)), cannon(0), burns(focus()) },
    { cannon(0), cannon(0), burns(cannon(0)), burns(cannon(0)) }, -- she is behind you
  },
}
