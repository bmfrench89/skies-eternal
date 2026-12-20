-- text/me362b.lua: the Twin Dragon Pagoda's 1A Great Gate Hall, the mod's own lines.
-- Written by tools/mods/twin_dragon_pagoda/gen_rooms.py.
return {
  k4000 = { speaker = [[Go back down the stair to the dock?]], "[Go.]\\n[Stay.]\\e" },
  k4600 = { speaker = [[West, the Gold wing: the Lantern Corridor.]], "[Go.]\\n[Stay.]\\e" },
  k4601 = { speaker = [[East, the Silver wing: the Koi Garden.]], "[Go.]\\n[Stay.]\\e" },
  k4602 = { speaker = [[North, past the Twin Seal Door: the stair hall.]], "[Go.]\\n[Stay.]\\e" },
  k4602_shut = { "\\h(\x81@)The\x7FTwin\x7FSeal\x7FDoor\x7Fis\x7Fsealed.\x7FTwo\x7Fhollows\x7Fin\x7Fit\\nwait\x7Ffor\x7Fa\x7Fgold\x7Fscale\x7Fand\x7Fa\x7Fsilver\x7Fscale.\\e" },
  k4602_open = { "\\h(\x81@)The\x7FGold\x7FScale\x7FI\x7Fand\x7Fthe\x7FSilver\x7FScale\x7FI\\nfit\x7Fthe\x7Fhollows.\x7FThe\x7FTwin\x7FSeal\x7FDoor\x7Fopens!\\e" },
  k4603 = { speaker = [[Ride the lantern lift up to the Moon Font?]], "[Ride\x7Fit.]\\n[Stay.]\\e" },
  k4603_dark = { "\\h(\x81@)The\x7Flantern\x7Flift\x7Fis\x7Fdark\x7Fand\x7Fstill.\x7FSomething\\nabove\x7Fmust\x7Fwake\x7Fit.\\e" },
  k4604 = { "\\h(\x81@)A\x7Fspring\x7Fwells\x7Fup\x7Ffrom\x7Fthe\x7Fstone\x7Ffloor.\\nHP\x7Fand\x7FMP\x7Fare\x7Frestored.\\e" },
}
