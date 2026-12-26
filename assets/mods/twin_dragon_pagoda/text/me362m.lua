-- text/me362m.lua: the Twin Dragon Pagoda's 2H Drum Tower, the mod's own lines.
-- Written by tools/mods/twin_dragon_pagoda/gen_rooms.py.
return {
  k4000 = { speaker = [[Back to the Outer Gallery?]], "[Go.]\\n[Stay.]\\e" },
  k4600 = { speaker = [[Through the Twin Seal Door to the stair hall?]], "[Go.]\\n[Stay.]\\e" },
  k4600_shut = { "\\h(\x81@)The\x7FTwin\x7FSeal\x7FDoor\x7Fis\x7Fsealed.\x7FTwo\x7Fhollows\x7Fin\x7Fit\\nwait\x7Ffor\x7Fa\x7Fgold\x7Fscale\x7Fand\x7Fa\x7Fsilver\x7Fscale.\\e" },
  k4600_open = { "\\h(\x81@)The\x7FGold\x7FScale\x7FII\x7Fand\x7Fthe\x7FSilver\x7FScale\x7FII\\nfit\x7Fthe\x7Fhollows.\x7FThe\x7FTwin\x7FSeal\x7FDoor\x7Fopens!\\e" },
  k4601 = { speaker = [[The great drum. Beat it?]], "[Beat\x7Fit.]\\n[Not\x7Fyet.]\\e" },
  k4601_beaten = { "\\h(\x81@)The\x7Fbeat\x7Frolls\x7Fout\x7Fover\x7Fthe\x7Fgalleries.\x7FThe\\nwind\x7Fstops\x7Fto\x7Flisten,\x7Fand\x7Fdoes\x7Fnot\x7Frise\x7Fagain.\\e" },
  k4601_after = { "\\h(\x81@)The\x7Fdrum\x7Fstill\x7Fhums.\x7FThe\x7Fwind\x7Flies\x7Fquiet.\\e" },
  k4602 = { "\\h(\x81@)In\x7Fthe\x7Fdrum's\x7Fshadow:\x7Fa\x7FChalice\x7Fof\x7FBlood!\\e" },
  k4602_empty = { "\\h(\x81@)The\x7Fchest\x7Fis\x7Fempty.\\e" },
  k4602_full = { "\\h(\x81@)You\x7Fcan\x7Fcarry\x7Fno\x7Fmore\x7Fof\x7Fthese.\\nYou\x7Fleave\x7Fthe\x7Fchest\x7Fshut.\\e" },
  k4603 = { "\\h(\x81@)Drumsticks\x7Fas\x7Flong\x7Fas\x7Foars\x7Flie\x7Fon\x7Ftheir\x7Frack.\\e" },
  k4604 = { "\\h(\x81@)From\x7Fhere,\x7Fthe\x7Fwhole\x7FGold\x7Fwing\x7Fis\x7Fin\x7Fview.\\e" },
}
