# World map functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_80090A7C: centre of a 2400-unit grid cell

Unit: `src/matching/fn_80090A7C.c` (decomp)

Game: the world map is tiled in 2,400-unit cells; the cloud walls (fldStorm1) and other
grid-following objects sit at fixed offsets inside the cell that holds the ship, so they
travel with it.
In: input, a world position (x, z).
Out: nothing; writes the centre of its cell to output (x from 8400, z from 7200, y = 0).
Side effects: none.
Confirmed: read from code; the storms' positions in Dolphin memory at frame 34,602 sit at
multiples of 600 and 1,200 units from their cells' corners (PR #68; docs/game/world-map.md,
"The cloud walls are storms on a grid").

## fn_80090BE4: grid cell steps of a position

Unit: `src/matching/fn_80090BE4.c` (decomp)

Game: finds which 2,400-unit world-map cell the ship is in, for the objects re-anchored
around it each frame.
In: position (x +0x00, z +0x08); state, the previous cell steps.
Out: 0x43 when the steps are zero, 0x41 when both are within the shared threshold, 0x4E
otherwise.
Side effects: updates the state's steps, wrapping x across -5..5 and z across -4..4.
Confirmed: read from code (PR #68; docs/game/world-map.md, "The cloud walls are storms on a
grid").

## fn_800C1A50: pick the current encounter entry and enemy table

Unit: `src/matching/fn_800C1A50.c` (decomp)

Game: chooses which random-encounter entry applies where the player is: on the world map (route
0x63) by the area sub-index `lbl_80346CD8` (1..15) and the mode in `lbl_80310A1C[6]`; off it the
map's single tables.
In: none; the encounter table `lbl_80346D24` (.ect) and enemy records `lbl_80346D20` (.enp),
both loaded by fn_800C24CC; `lbl_80311AC0 +4` (the route).
Out: 1 when the entry/base pair changed, else 0 (also 0, with the cache cleared, for a "DM"
entry or one whose u16 at +2 is 0).
Side effects: caches the pair in `lbl_803474BC`/`lbl_803474B8`. An unknown mode leaves the kind
unassigned (retail reads the uninitialised value).
Confirmed: the port crashed here at frame 34520 as the world map opened because the .ect never
loaded (`lbl_80346D24` null): retail's "%sa%03da.ect" format has no argument for `%03d` and
takes r6 = 0x63; the fn_800C24CC override passes it (Dolphin breakpoint, a099a.ect at frame
34541; PR #46; the development notes). Its own override was retired on
identical IR (PR #54).

## fn_800CF6A8: ship climb rate eased near the altitude limits

Unit: `src/matching/fn_800CF6A8.c` (decomp)

Game: on the world map, slows the ship's climb or dive as it nears the height bands (inferred
from code: Little Jack cannot fly above 150 or below -150 without class bits 0x10/0x20).
In: value, the velocity (+0x04, the vertical part); amount, the position (+0x04, height);
the ship class lbl_802E1154[lbl_80310A1C[6]] (flags +0x04).
Out: nothing.
Side effects: scales value +0x04 toward zero past the thresholds; skips the inner band when
the class has 0x10 (climbing) or 0x20 (diving).
Confirmed: read from code; called from fn_800CFDF0 in scene 99. Reads the ship records at
their retail 0x20-byte stride, one of the readers that settled their layout (PR #46;
the development notes, "Evidence").

## fn_800D1028: ship actor message 0: motion init and sway

Unit: `src/matching/fn_800D1028.c` (decomp+transform: layout)

Game: Little Jack's gentle sway on the world map, set up when its actor starts (fn_800D1B5C
installs it for message 0).
In: obj, the ship actor (+0x164 motion magnitude, +0xC0 sway angle, its entry table).
Out: an int.
Side effects: initialises the motion state and saved position, writes the sway height +0xB8
= factor * sin(+0xC0) with factor = (1 - |+0x164| / field_08) * k, field_08 being the ship
record's first float.
Confirmed: a NaN in +0xB8 hid the ship in the port until its divisor was read at retail
layout; afterwards it sways in step with Dolphin from 34520 to 35200 (PR #46;
the development notes).

## fn_800D1174: ship motion step and sway

Unit: `src/matching/fn_800D1174.c` (decomp+transform: layout)

Game: each frame, Little Jack's sway on the world map.
In: obj, the ship actor (heading +0x48, bank +0x6C, +0x164, +0xC0).
Out: nothing.
Side effects: saves the heading and adds +0x6C, runs fn_800D0E78 and fn_800D0CC8, writes
+0xB8 = (1 - |+0x164| / data->+0x08) * 0.3 * sin(+0xC0) and advances +0xC0 by 256, then
restores the heading.
Confirmed: called from the route update fn_800D1630; the same sway as fn_800D1028, matched
against Dolphin's actor bytes (PR #46; the development notes).

## fn_800D1324: ship actor entry table (sway divisor)

Unit: `src/matching/fn_800D1324.c` (decomp+transform: layout)

Game: builds the ship actor's resource entries when Little Jack is set up, including the
divisor of its sway.
In: owner, the ship actor; the ship records lbl_802E1154.
Out: nothing.
Side effects: allocates the entry list at actor +0x25C, initialises each entry's resource
mode, and sets the header's field_08 to the first float of ship record `mode`
(`*(float *)(lbl_802E1154 + (mode << 5))`; 3.0 or 4.0 in Dolphin).
Confirmed: it read 0 there while the records had a 40-byte host layout, and 0/0 made the
sway NaN and the ship invisible (port ~34520). Curated at retail layout the ship draws (PR #46;
the development notes, "A missing model can be a NaN
in its actor").

## fn_800D1630: ship route update per frame

Unit: `src/matching/fn_800D1630.c` (decomp)

Game: each frame of flying Little Jack: moves it by the controls, reveals the map under it,
pushes it out of walls and asks whether it may stay; a refusal puts it back, so it stops or
slides along a wall. On map 0x63 x wraps across +-8400 and z across +-7200.
In: task (+0x24, the ship's route record).
Out: nothing.
Side effects: runs fn_8016E1D8 (with &route->position_038), fn_800CFDF0, fn_8011513C,
fn_80115EAC, fn_80117290 and fn_80114950; restores the position on a refusal; publishes
the position into lbl_8030A794 +0x54..+0x68; eases lbl_802E1118 by 0.9.
Confirmed: runs whenever the ship flies in the port's routes (PR #88;
docs/game/world-map.md, "What stops the ship"). Its &position passed to fn_8016E1D8 as a u32
was the ASan SEGV as the world map opened (PR #46; the development notes, "A pointer the
decomp passes as u32").

## fn_800D5348: fldFogch, fog colour and range by region

Unit: `src/game/field/fn_800D5348.c`

Game: the "fldFogch" route object. It blends a fog colour and two range values from seven
points round the player, the fog counterpart of fldLightch. On the world map and the
other routes fn_800C8D90 accepts it retires at once, because fldColorsky (fn_8009A700)
sets the fog colour there.
In: the route task; its option list (seven records of x, z, two range values, red, green,
blue, and an eighth used below the height threshold); the player object lbl_80347450.
Out: nothing.
Side effects: sets the fog record's colour (fn_80100700) and its two range values
(fn_801006E0); state 0xFF retires the task.
Confirmed: read from code; the world map's records read from the
disc's `a099a.mld` (2026-11-15). Not seen in a run. See docs/game/world-map.md, "The sky is
seven skies blended".

## fn_800DCF18: fldHakken2 discovery box

Unit: `src/matching/fn_800DCF18.c` (decomp+transform: layout)

Game: a hidden landmark on the world map (the first, due south of the start, is the
Pirate's Grave): the compass spins near it and A finds it.
In: task (the route object; params width +0x30, height +0x34, discovery id +0x38); the
player ship lbl_80347450.
Out: nothing.
Side effects: builds the box's render shape; skips to state 2 when event flag 0xB54 + id is
already set; sets lbl_80346CE4 bit 0 while the ship is inside the box; tears down its
resources in state 0xFF.
Confirmed: the first discovery plays through in the port and Dolphin from the same save
(PR #71; docs/game/world-map.md, "Discoveries").

## fn_800EF734: Map screen location name label

Unit: `src/matching/fn_800EF734.c` (decomp)

Game: on the Map screen, the name box of a location: a white box, a pointer triangle from the
location to the box, and the fading name.
In: index (fewer than 29 locations); the anchors at lbl_80346E14 +0x334 + 8 * index.
Out: nothing.
Side effects: draws the box (fn_801D78A8), the triangle (fn_801D7868, submitted with
fn_801D78EC) and the text (fn_801E2EE4).
Confirmed: the port drew two brown triangles Dolphin doesn't; skipping draws one at a time
pointed at this label's triangle, whose record's 32-bit enabled word (+0x08) had been
declared a pointer. Retail draws it at alpha 0 until a label fades in (PR #76;
the development notes, the Map screen's sprite groups).

## fn_800F0A18: fldLightch, ambient tint and main light by region

Unit: `src/game/field/fn_800F0A18.c`

Game: the "fldLightch" route object. On the world map it relights the scene as the ship
moves: seven points each hold an ambient tint and the main light's colour and direction,
and every frame it blends them by distance (fn_80090598) at the player's position.
In: the route task; its option list (a count, then seven records of x, z and nine
floats: tint RGB, light colour RGB, light direction); the player object lbl_80347450;
lbl_803473A8.
Out: nothing.
Side effects: writes scene light record 2, the tint (fn_801D995C, which copies it to
record 7), and record 3, light 0's direction and colour (fn_801D9864, copied to record 8).
State 0xFF retires the task.
Confirmed: in Dolphin (2026-11-15, Mid Ocean): writing other tints, colours and
directions into the loaded list relit the islands, the ship, rocks and sky fish on the
next frame, and the game never wrote the list back (the development notes, "Step
0 results"). The seven records were read from the disc's `a099a.mld`. See
docs/game/world-map.md, "The sky is seven skies blended".

## fn_8010A834: fldMoon2, the moon that rises as the player approaches

Unit: `src/matching/fn_8010A834.c` (decomp+transform: prototype, layout)

Game: the "fldMoon2" route object: a moon quad that rises from the horizon and fades in as the
player nears an option point, across the world map's 16800 x 14400 wrap.
In: the route task and its option record (point x/z, distance, scale, alpha, mode); the player
object lbl_80347450.
Out: nothing.
Side effects: state 0 registers the model's textures and initialises the shared quad
lbl_80305D10 (fn_8009090C); state 1 sets the quad's height (2000 * sine of the approach angle),
position and alpha (all four colours alpha << 24 | 0xFFFFFF) and draws it through fn_8009076C
under its own projection; nothing is drawn while 1.04 * distance exceeds the option's distance.
Confirmed: read from code. It read the effect quad at offsets that disagree
with fn_8009076C's host view until 2026-12-23, and drew a line instead of a moon (the comment above
the function has the case).

## fn_800FB6F4: a world-map pursuer (route follower that hunts the ship)

Unit: `src/game/field/fn_800FB6F4.c`

Game: a ship that flies a loop of waypoints on the world map and comes after the player's
ship inside its territory; reaching the player starts its script, which is how a roaming
ship battle begins. fn_800F8A50 is its twin with a guard that can end it.
In: the task; its actor's record (+0x1C8), whose parameter list is a count-prefixed word
array. Counting back from its last word n: n-5 an event flag number, n-4 the territory
radius, n-3 the contact distance, n-2..n the territory's centre. The player's actor
lbl_80347450.
Out: nothing.
Side effects: ends itself (state 0xFF) once the event flag is set. Inside the territory
(short way round the 16,800 by 14,400 wrap) it sets the mover lbl_80346E28 to fn_800FE688,
else to the waypoint mover fn_800FEAF4. While hunting it plays a sound every distance / 7
frames (fn_80217FF4(8, 5, 14)), publishes its bearing (lbl_803470AC) and a texture
(lbl_803467A0) for fn_8016BF54, and inside the contact distance sets the latch lbl_80347444
and starts the record's script (fn_80210550), setting lbl_80346E2C. States 1 to 3 accelerate,
cruise and brake along the waypoints; 5 waits for the ship to move away after a battle; 0xFF
saves a 0x70-byte snapshot under the object's id (fn_8008F9B8), which state 0 restores.
Confirmed: read from code (2026-11-15; docs/game/world-map.md, "Ships that hunt you"). Not
watched in a run; which map objects use it has not been read.

## fn_800FE688: steer a pursuer toward the player's ship

Unit: `src/game/field/fn_800FE688.c`

Game: the pursuers' movement while they hunt: turn toward the ship by a limited angle, move,
and pitch and bank into the turn.
In: the pursuer's actor: position +0x38, direction +0x24C, and the record's parameters
(+0x1C8, then +0x10): turn limit +0x2C, bank gain +0x30, bank mode +0x34. The player's actor
lbl_80347450.
Out: nothing.
Side effects: rotates the direction toward the player about their common normal by at most
the turn limit, adds it to the position, eases the pitch (+0x44) toward the climb, clamped to
30 degrees, sets the yaw (+0x48) from the direction and smooths the bank (+0x4C). Does nothing
while bit 0x8000 of lbl_80310B3C + 0x88 is set or lbl_803473A8 is 0.
Confirmed: read from code (2026-11-15), with the decompiled source for the function.

## fn_80114B24: ship class barrier test

Unit: `src/matching/fn_80114B24.c` (decomp)

Game: refuses a sky surface the ship's class can't pass: barrier walls of types 1/30, 3, 5
and 7 need class bits 1, 2, 4 and 8 (type 3 is also refused with bit 2 while the ship is at or
below lbl_80349E00, 150); on the world map (0x63) the ship can't climb above 150 without 0x10
or sink below -150 without 0x20. The Little Jack after Pirate Isle is class 0, with no pass
bits.
In: active (fn_80114950 passes 1; with 0 it only checks flags 0x1800 and the height
difference); position; y, the comparison height; the candidate surface (flag 0x8000, type
`(flags >> 8) & 0x7F`); the class lbl_802E1154[lbl_80310A1C[6]] (flags +0x04).
Out: 1 when the surface refuses the ship, else 0 (with active 0: 1 when it passes).
Side effects: none.
Confirmed: mapped at the ship's altitude with skymap, and the ship stopped against a wall at
(2157, 2138) (PR #88; docs/game/world-map.md, "What stops the ship").

## fn_8011513C: push the ship out along its axes

Unit: `src/matching/fn_8011513C.c` (decomp+transform: widen)

Game: part of what pushes Little Jack out of walls each frame before the position test.
In: position; object, the ship (its axes); the class's first float (lbl_802E1154 at the
retail stride) as the extent scale.
Out: whether a correction was applied.
Side effects: moves the position to the hit extent on a near-axis hit.
Confirmed: read from code (PR #88; docs/game/world-map.md, "What stops the ship";
the development notes list it among the retail-stride readers).

## fn_80115BBC: ship position retry and slope check

Unit: `src/matching/fn_80115BBC.c` (decomp)

Game: helps settle Little Jack's new position (called from fn_80115EAC and fn_801157E4):
retries a blocked move with a shorter step and rejects too steep a vertical change.
In: position, direction, collision state; the class's first float (lbl_802E1154 at the
retail stride) in the vertical threshold.
Out: signed success.
Side effects: updates the position and the surface flags.
Confirmed: read from code; one of the readers of the ship records at their retail stride (PR
#46; the development notes).

## fn_8016DBAC: mark world-map cells explored

Unit: `src/matching/fn_8016DBAC.c` (decomp)

Game: the world map's explored area: the cells under the ship (and its quarter-cell corners)
are marked explored.
In: cell (out: the position's cell, s32 x and y); position; the zoom lbl_80310A1C[0x30],
the grid descriptors lbl_802E8F00 and land masks lbl_802E8F48.
Out: nothing.
Side effects: sets explored bits 0x520 + y * 14 + x in the event flags lbl_80310B3C (14x12
grid); writes the 8-byte cell.
Confirmed: an ASan SEGV at 0x4585EB78 as the world map opened (~34500): it read the position
from a pointer's low half, and wrote its 8-byte cell over a caller's 4-byte local (PR #46;
the development notes, "A pointer the decomp passes as u32").
