# Twin Dragon Pagoda

**Twin Dragon Pagoda** by bmfrench89: a three-floor dungeon in the upper sky for *Skies of
Arcadia Legends*, above Yafutoma. Made for Skies Eternal; its home is
https://github.com/bmfrench89/skies-eternal. Being built: the plan and what each step adds are in
the fork's `docs/twin-dragon-pagoda.md`.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the launcher
(Mods, Installed mods). The mod holds no game data: the three floors and the summit are the mod's
own, and the dock is built from your own disc as the game runs.

## What it adds so far (version 13, the plan's slices 1 to 6 but for the dock)

- **The way in**, `events/add/me099.lua`: once the Delphinus can fly above the high clouds,
  landing at Yafutoma asks whether to land or climb to the pagoda. It wraps Yafutoma's own
  landing, so it appears only where Yafutoma can be landed on.
- **Route 362, all 26 rooms**: the dock (362a), the Hall of Lanterns (362b to 362i), the Wind
  Galleries (362j to 362q), the Storm Sanctum (362r to 362y) and the summit (362z). The dock is a
  copy of one of the Great Silver Shrine's rooms (`files/`, as a `.from` file) with a script of its
  own; the room's door and things to look at are the pagoda's. `mod.txt` names the route Twin
  Dragon Pagoda for the save list and the second screen.
- **The Great Gate Hall** (362b, version 6), `files/field/a362b.mld`: the first room of the mod's
  own, an L-shaped hall made in Blender with its own floor to walk on. Red columns lead from the
  great gate to the seal door, a gold and a silver dragon coil round the last two, and an east
  wing ends at a round window over the pond. The doors to the two wings, the lantern lift and the
  spring each stand where they are touched, the camera follows as you walk, and you come in at
  the door you came through.
- **The first floor** (version 10), `files/field/a362c.mld` to `a362i.mld`: its seven other rooms are
  the mod's own too. In the Lantern Corridor four stone lanterns want lighting in the order of the
  year, and a poem on the wall says how; until then a charmed rope holds the Gold Shrine's doors.
  The Gold Shrine has the oni's ring of great drums, the Silver Shrine the maiden's mirror under
  the moon, and in each the scale lies on the altar until its guardian is beaten. The Koi
  Garden is out under the stars, with a red bridge, a pond and a waterfall with a secret; there are a
  storeroom and a hall with the great stair. A chest stands open once you have emptied it.
  `tools/mods/twin_dragon_pagoda/build_rooms.py` makes all eight rooms from nothing.
- **The second floor** (version 11), `files/field/a362j.mld` to `a362q.mld`: eight more rooms of the
  mod's own. Gusts sweep the Outer Gallery and carry you back unless you shelter behind its
  gold screens, and a great drum in the north tower can still them. Then the rope bridge to the
  Bell Garden can be crossed, where five bells want ringing in the order a tablet in the Hall of
  Scrolls gives before the Tengu Lord comes. Snow falls through the roof of the Silver Shrine, a broken
  dragon lies in the Collapsed Hall beside the hole down to the Koi Garden, and two flights of stairs
  lead up from behind the second Twin Seal Door.
- **The third floor** (version 12), `files/field/a362r.mld` to `a362y.mld`: the last eight, under the
  storm. A maze of pillars has the floor's middle. In the west, lightning strikes the three bronze plates of
  a bridge in turn; a plate hums before its bolt, and the straw between them is safe. Behind it are
  the thunder kirin's altar and a cracked wall. In the east, three pools in the rain bar the way to
  the mist serpent, and their wheels want turning in the right order. Moonlight falls through the roof
  into the Moon Font, and the twins' tails hang over the opening until they are beaten.
- **The summit** (version 13), `files/field/a362z.mld`: the court on the roof, in the storm. Kinryu lies over
  the broken rail in the west and Ginryu in the east, with a charmed rope before each, and the smoke of the
  censer in the middle calls them. When they have fallen the rain stops, the sky clears under the
  Blue Moon, and the Dragon Pearl shines on its altar until Aika takes its move. A round stone in
  the south-east then leads straight back to the dock.
- **The Moon Court** (version 7), `files/battle/s200.sml` and `s200.sst`: the seven fights have a
  place of their own, an eight-sided court on the pagoda's roof, open to the sky. The twin
  dragons chase the pearl in its floor, the Blue Moon hangs between the two columns they coil
  up, and paper lanterns drift over a sea of clouds with islands in it, past the rail.
  `tools/mods/twin_dragon_pagoda/build_court.py` makes it from nothing.
- **A dungeon inside** (version 2): in the dock, the Shrine's white walls are replaced by the mod's
  own stone-and-timber interior: flagstone floors, rough masonry, dark posts and beams, a
  coffered ceiling, paper lanterns and braziers, torii before the passages and a twin-dragon
  medallion in the floor. It is a patch on the disc's room
  (`files/field/pagoda_028g.mld.patch`, named on the second line of `a362a.mld.from`) that holds
  only the mod's own geometry and pictures, made by
  `tools/mods/twin_dragon_pagoda/build_dungeon.py` from Blender and drawn textures. The
  room's floor and walls stand where the disc's did, so where you can walk is unchanged.
- **The way up**: each floor's Gold wing (west) and Silver wing (east) end at an altar with a
  dragon scale; a floor's two scales open its Twin Seal Door. The lantern lift joins the
  Great Gate Hall and the Moon Font once the Moon Font is reached, a hole in the second
  floor drops to the Koi Garden, and the Moon Font heals and saves.
- **The guardians and the twins** (version 3), `enemies.lua`: each altar's guardian must be
  beaten for its scale and the chest behind it, and Kinryu and Ginryu wait on the summit.
  The seven fights share one story battle row (255); the altar sets its fight's flag and
  the row picks the fight by it. Each fighter is a copy of a disc enemy (its looks and
  moves) with its own stats, rated for the floor and the party's level, and its own AI:
  Ikazuchi's drum roll, Utsusemi's turning mirror, Hayate's crows, Shirasagi's lullaby,
  Raikirin's charged bolt and storm mantle, Kiri-orochi's mist shades, and the twins'
  rage when one is left. Hayate's crows and Kiri-orochi's shades are called back with the
  row's `summon_instead` and `summons_fill_fallen` options. With a second screen, the element
  chips show what each one resists as the round begins. A save made before version 3, which
  already holds the scales, can still fight all six guardians.
- **The Dragon Pearl** (version 7): once the twins have fallen, the pearl on the roof's altar
  teaches Aika a new S-move, which costs 28 SP and strikes every enemy. A gold and a silver
  dragon rise beside her, wind round the pearl, sweep through the enemies twice and close into
  a ring, and the pearl falls. The move is `tables/dragon_pearl.lua`, its scene is in
  `effects/bchara/`, and its models and cameras are in `files/beff/d240630000.mlk`, which
  `tools/mods/dragon_pearl/build.py` makes from nothing. With the mod turned off the move is
  not listed, and the save keeps it.

The rooms, their lines and the copies are written by `tools/mods/twin_dragon_pagoda/gen_rooms.py`
from one table; edit the table and run it again rather than editing the rooms. Its flags are
0xD00 to 0xD3F (`assets/mods/README.md`).

Still to come: a dock of the mod's own, the monsters of its own made in Blender (the fights borrow disc
enemies' looks for now), and an island in the sky.
