# Restorations

What the Dreamcast game showed and Skies of Arcadia Legends changed, put back: `--cigar`,
`--dreamcast-fog`, and `--dreamcast-textures <dir>` for the pictures, which the port makes
from the player's own Dreamcast discs. The launcher has them under Graphics. The game's flags
are off unless given, so scripted runs and Dolphin comparisons show Legends; the launcher's
fog and cigar switches start on (Endymion, 2026-12-21), since a default should be the scene as
it was made, and a player can't miss what a switch they never opened would have shown. The
textures can't start on: the port ships none, and they come only from an import.

## Gilder's cigar (`--cigar`)

On the Dreamcast, Gilder smokes when Vyse meets him in his cabin (scene `me222af20` of
`field/me222a.sct`). Legends, in Japan too, deleted the script commands that show the cigar,
its smoke and his drawing on it, and left everything they used on the disc. `--cigar` puts
them back as the script loads, so it needs no Dreamcast disc and reads nothing but the
GameCube's. [src/features/scripting/cigar.c](../src/features/scripting/cigar.c) lists each
command and where it goes. A field script from a scripts folder that no longer has the
lines is left as it is.

`tools/routes/gilder-introduction.cheat` and `.txt` reach the scene from a late save. It was
watched through on the US disc; with French from the European disc alone and with the
Japanese text the change is made and the scene plays to the cabin's second half, the close-up
not watched.

His parrot has a cigar too on the Dreamcast: a node of its model at the beak, with a texture
of its own (`tc901505`). In the field's models (`a222af20`, `a222af21`, `a116ag03`,
`a297af20` and `a299a22.mld`) Legends put a triangle too small and clear to see in that
node's place, and the smoke still rises from an empty beak. The cigar stayed in
`beff/pcwin.mlk`. With `--cigar` the node gets a cigar the port draws itself, in plain
colours, as the model file loads
([parrot_cigar.c](../src/features/restorations/parrot_cigar.c)); nothing is copied from a
disc. It was looked at in Gilder's introduction (`a222af20`) on the US disc, not in the
other four files' scenes.

### What else changed in the scene scripts

Each scene script the two versions share was compared command by command, the Japanese
Dreamcast's against the US disc's, for motions, props, figures, sounds and effects. The
cigar is the only cut of its kind. What else the US disc's lack or have changed:

- debug menus, test scenes and the messages they print;
- scenes retimed for the GameCube's loading, and commands moved within a scene;
- one gesture: the Nasr merchant of `me018a` (`M04010`) greeted Vyse and saw him off with a
  motion each, and Legends leaves him standing, so the shop opens sooner;
- one figure fewer in the crowd of a cut in `me298a` and `me250a` (`L21cut11`, object 31012),
  and one object fewer in `me116f` (`me116fg13`, 32500); what that object is wasn't looked up;
- fog and light values, which Legends retuned in the presets every script carries.

Vyse's line about his father's cigars (`Ms002d002`) is in the Japanese Legends too. Only the
English text leaves them out, so it is a matter of translation.

## The Dreamcast's textures

Legends keeps the Dreamcast's textures under the same names in files of the same names. Of
the 26,456 names the US GameCube disc and the Japanese Dreamcast discs share, four groups are
worth having:

- **Originals**: pictures Legends painted over. Vigoro's bare chest got an undershirt,
  Belleza's dancer's costume a strap, faces lost the flush of drink, wine and spirits turned
  blue and green, two men lost the cigar from the corner of the mouth, and the coffin icon in
  `battle/pcwindow.mld` its cross. The list is `originals[]` in
  [dreamcast_textures.cpp](../src/features/restorations/dreamcast_textures.cpp), made by
  comparing every pair and looking at those that differ. Copies Legends left alone are
  skipped. 26 files from the US disc.
- **Full size**: textures the GameCube has at a smaller size, most of them battle effects. 3,998 files from the US disc.
- **Faces**: the 64x64 faces and expressions (blinks, squints, grins) that Legends kept at the
  Dreamcast's size but stored in the GameCube's block compression (CMPR), which gives each 4x4
  block of pixels four colours on one line: the whites of the eyes go grey, lashes and pupils
  blocky. The Dreamcast's vector quantisation keeps them. The rule, in `is_face`: a field
  face is named `tcNNNNnn` with `nn` 10 or more (10 the face, then its expressions; below 10
  are the body, hair and clothes), a battle crew face `tkcrNNNN`, and the GameCube's copy is
  64x64 CMPR with a Dreamcast picture of the same size that looks alike. Every one of a
  character's expressions goes, so a blink doesn't change the face's look. The rule names two
  pictures that are not faces (`tc901910`, `tc901917`), which `not_faces[]` leaves out. The
  faces Legends drew again at 128 (from the Dreamcast's 64) are sharper as they are and stay.
  597 files from the US disc (a picture several faces share is one file).
- **Clouds**: the sky of the opening, where Fina's ship flies over the clouds at night
  (`field/a201a.mld`). The GameCube stores these textures with 16- or 256-colour palettes
  holding 6 to 8 steps of transparency, where the Dreamcast has 14 to 16, so thin cloud and
  soft edges break into blotches. The list is `clouds[]`: the night sky's wisps `bg_cldt6`
  over the ship, the haze `hor_004` at the cloud sea's horizon, the big white clouds under
  the ship, `ei000801` and `ei000802` (128x128 pure white with the shape in a dithered alpha,
  drawn as linePut quads; C4 with an RGB5A3 palette and mipmaps on the GameCube, 8 steps of
  alpha, where the Dreamcast's ARGB4444 has 16; compared in Flycast), and the same
  kind of sky elsewhere: the cloud layers `bgcl0101` and `bgcl0102` (`a002aa09.mld`), the
  evening haze `ob020111` and sunset glow `ob020113` (`a002ayuu.mld`), the day cloud
  `ob020009` (`a002ahiru.mld`, and the title's `a299a00.mld`), and Valua's sky, `bgcl1100`
  and `bgcl1200` (`a034a.mld`). Found by comparing every paletted texture of those files with
  the Dreamcast's of the same name and size and keeping those whose Dreamcast copy is
  smoother; which draw in the opening was checked by giving each a solid colour in a run.
  Fina's hair (`hi002006`, `tm002006`) has the same fault, but is no sky and is left out.
  11 files from the US disc (a name may have more than one GameCube copy). The Dreamcast
  also fogs this scene toward navy (0x14143C) where Legends draws it with `GX_FOG_NONE` (the
  colour is kept), so part of the Dreamcast's softer, greyer look is that fog, which the
  textures alone don't bring back: `--dreamcast-fog` does (below).

Pictures that were laid out again for a new model (Vyse, Aika, Drachma, the crew's hands)
would not fit the GameCube's, so they are left out.

### Importing

In the launcher, Graphics > Dreamcast textures has an import button, as the soundtrack has
([launcher.md](launcher.md)). Without it:

```
skies-eternal --import-dreamcast-textures ~/skies-dctextures --disc <GameCube image> \
    --dreamcast-disc <Disc 1> --dreamcast-disc <Disc 2>
```

Dreamcast discs are `.chd`, or `.gdi` with the tracks beside it. It took 14 seconds on the
Mac. No hash or picture from a disc ships with the port: the import reads the GameCube disc
for the names and hashes, `dcaudio --textures` (the separate program that reads Dreamcast
discs, decision 0018) copies the matching pictures, and the game decodes, pairs and writes
them ([decision 0051](decisions/0051-dreamcast-textures.md)). The folder holds
`originals/`, `full-size/`, `faces/` and `clouds/` (PNGs under Dolphin's names,
[texture-packs.md](texture-packs.md)) and `contents.txt`, which says what each file is. A
folder imported before the faces and clouds (2026-12-20) lacks those two: import again.

The pairing goes by file and name, then, for a full-size one, a face or a cloud, by whether
the two look alike shrunk to 16x16, since a name is sometimes used again for another picture.

### Playing with them

`--dreamcast-textures <dir>` loads all four groups. `--dreamcast-textures-use` takes a comma
list of those to load (`originals`, `full-size`, `faces`, `clouds`; one name, as before, is
that one alone), and `--no-dreamcast-faces` or `--no-dreamcast-clouds` takes one out of it.
The launcher's Which Dreamcast textures picks among the originals and the full-size ones, and
its Dreamcast faces and Dreamcast intro clouds switches, on by default, take those out. They
mix with `--textures`: an original shows over a pack's repaint of the changed picture, and a
pack's picture over a full-size one, a face or a cloud. The HD pack
of 2026-12 (hd-pack-play-3) has 23 of the 26 originals and 143 of the 3,998 full-size ones,
so nearly all the effects are ones it lacks.

### Checked

On the Mac, 2026-12-15, with the US disc and the Japanese Dreamcast discs: Vigoro's cell
(`me116a`), Belleza at the Temple of Pyrynn (`me109a`), the drunk sailors (`me242a`) and
Pyrun and Electrulen in the deck battle of session 35, each run with and without. The originals fit the
GameCube's models in those scenes. The other originals, other GameCube regions and Western
Dreamcast discs have not been tried.

## The Dreamcast's scene fog (`--dreamcast-fog`)

In the opening, Fina's little ship flies over the clouds at night while the Valuan ship
hunts it (`field/me201a.sct`, `field/a201a.mld`). On the Dreamcast the ships and the big
white clouds sink into the night's navy; in Legends they stand out bright. The scene script
is the same on both discs (the Japanese Dreamcast's `me201a` and the US GameCube's): its
`fade_mode_on` asks for the colour 0x14143C with the fog's amount 1 at the height plane (1
away) and 0 at the width plane (2000 away), a fog that thins with distance. The difference is
the code that draws it.

- The Dreamcast builds its PowerVR fog table from the scene's fade layer (US `1ST_READ.BIN`,
  `0x8C0CC634`, called from `0x8C0CB5E0` whenever the layer changes; the layer is at
  `0x8C5820EC`, laid out as the GameCube's `fade_layer_current`). Each of the 128 entries is
  the fog at a depth, from the width plane in (entry `i` at `width / (2^(i>>4) * (1 +
  (i&15)/16))`, the depths the hardware's 1/w lookup gives with the `FOG_DENSITY` that
  `0x8C282A88` makes from the width): `start` nearer than the height plane, `end` beyond the
  width plane, and the straight line between. The width plane is at least 1 away and the
  height plane at least a 256th of it. Nothing there asks which way the line runs. Found
  through the field script dispatch table (`0x8C3FA9A8`, laid out as the GameCube's
  `0x802F7940`): opcode `0x6D`'s handler `0x8C054360` calls the range, colour, level and
  mode setters as `script_cmd_fade_mode_on` does.
- Legends draws the layer with GX's fog in `fade_layer_apply_fog`, which fogs only when the
  end is above the start (a fog that thickens with depth, drawn as GX's exponential fog) and
  otherwise calls `GXSetFog(GX_FOG_NONE)`. A run of the opening
  (`tools/routes/opening-antonio.txt`) shows the layer at start 1, end 0 from frame 4511 to
  past 4900, and about 170 `GX_FOG_NONE` a frame. Legends did rewrite one of the scene's
  commands into a range it draws (`0x0C74` on the Dreamcast, start 1 and end 0 over 1190 to
  1200; 0.9 to 1 on the GameCube), and left the rest.

Eleven other scene scripts ask for a fog that Legends turns off the same way: one that thins
with distance, or one of the same amount at every depth (start equal to end, which is no
range either). Their commands are the same on the US Dreamcast and GameCube discs, but for
two that Legends rewrote into a range it draws (below).

`--dreamcast-fog` draws such a layer as the Dreamcast does wherever a GX linear fog matches
the Dreamcast's table within a hundredth over the camera's whole range (1.1 to 60000 in these
scenes), worked out for each layer as it is drawn
([dreamcast_fog.c](../src/features/restorations/dreamcast_fog.c)); there is no list of
scenes. A line that falls to nothing is a GX linear fog with its planes the other way round
(from the width plane to `width + (height - width) / start`); it is exact from the height
plane out, and nearer than that the Dreamcast holds `start` where the line goes on rising, so
it matches only when the height plane is close to the camera. A fog of one amount everywhere
is a line so nearly flat that it rises by a five-hundredth over the camera's range. A fog
that thins to an amount above nothing, holds an amount below full up to a plane and then
falls, or steps at one plane has no GX line, and stays as Legends has it. So does one gone
within 10 units of the camera: it covers only the layers drawn against the camera, which the
Dreamcast leaves unfogged (`me204a` below). The launcher's switch starts on (above); the
flag is off without it. It needs no disc but the GameCube's, and goes with the Dreamcast intro clouds (the
textures), which make the clouds under the ship as soft as the Dreamcast's.

| Scene | What it is | Fog asked (colour; amount at the height plane to the width plane) | Drawn? |
| --- | --- | --- | --- |
| `me201a` | The opening: Fina's ship over the clouds at night | 0x14143C; 1 at 1 to 0 at 2000, and 0.5 to 0 over 1 to 100 | Yes. Flycast: fog per pixel median 0.68, port 0.69 at 4900 |
| `me013f` | Nasr burning, at night | 0x0C0908; 0.8 everywhere | Yes. Flycast median 0.799, port 0.796 to 0.797 (four frames); the scene, Vyse and the minimap darken on both |
| `me017a` | Crescent Isle, Vyse's first night alone (and later nights) | black; 1 everywhere, after the screen fades | Yes. Nothing shows: the screen is black on both with and without fog |
| `me101c` | Alfonso escapes on his ship after the opening | black; 0.9 everywhere, fading to 0 over 100 frames | Yes. Flycast median 0.890 / port 0.902 before the fade, 0.890 / 0.893, 0.763 / 0.770 and 0.309 / 0.317 through it; the sky unfogged on both |
| `me123c` | Glacia: the Purple Moon Crystal, before the Rhaknam | black; 1 everywhere, its colour from white to black | Yes. Nothing shows: it comes as the screen has faded to black, and the item message stays unfogged. Disc 2 on the Dreamcast, not run in Flycast |
| `me559a` | The Black Spell pirates' ship comes alongside | 0x9BAFF5; 0.05 everywhere | Yes. Flycast median 0.047, port 0.048 to 0.049 on the ship; the sky and clouds unfogged on both |
| `me002a` | Little Jack: Vyse visits Fina after she wakes | 0x141414; 0.9 at 2 to 0 at 20 | No: nearer than 2 the Dreamcast holds 0.9, GX would rise to 0.945 at the camera (off by 0.045). The Dreamcast's other command there, 0.85 to 0.7, Legends rewrote into a range |
| `me106b` | Valua: Dyne's execution | black; 0.7 out to 35, then 0 | No: a step at one plane has no line |
| `me109a` | The Temple of Pyrynn | 0x808064; 0.1 at 1 to 0 at 1000 (late in the sequence) | Yes by the rule (within a ten-thousandth), not reached in a run or in Flycast. Its first fog, flat 0.5 on the Dreamcast, Legends rewrote into 0.5 to 0.51, which it draws |
| `me115c` | Daccat's treasure | black; 0.8 at 10 to 0 at 11, 0.6 at 11 to 0 at 12 | No: 0.8 and 0.6 held up to the planes |
| `me204a` | The Pyrynn desert after the Belleza battle | black; 0.6 at 1 to 0 at 5 | No: gone within 10. Flycast shows it changing no pixel over its 300 vblanks; as a GX line it darkens the sand haze across the bottom of the screen by up to 0.58 |
| `me243a` | The Valuan airspace passport check | 0x141414; 0.4 at 1 to 0.2 at 20, 0.8 at 100 to 0.2 at 120 | No: the Dreamcast keeps 0.2 to the horizon, GX would fall to 0 |

Checked on the Mac, 2026-12-20, against Flycast running the US Dreamcast disc 1, each scene
reached by the warp its script runs, with its event flags and story variables set as the
story has them (`me123c` only on disc 2). The fog's amount per pixel is worked out from a
frame with and without fog, toward the fog's colour, over the pixels the fog can move; the
port's frames are matched to Flycast's by the frame each fog command arrives in (a game frame
is two vblanks). The text boxes (`me559a`) and the item message (`me123c`) come out the same
with fog as without; the minimap is fogged with the scene, as on the Dreamcast (`me013f`). A run of the opening
(`tools/routes/opening-antonio.txt`) takes its layers at frames 2811, 2906 and 4511 and leaves
the 0.4 held to 1190 (2564), as before, with median 0.696 at 4900.

## Gilder's name on the Delphinus (`--no-text-fixes` to turn off)

The US English text names Gilder "Giler" on one line, "Hey, Vyse... Before we set sail"
(message `Ms034a015`, in `field/me034a`, `me034d`, `me034g`, `me035d` and `me035g.sct`).
As each of those scripts loads, the speaker is put right
([field_hook.c](../src/features/scripting/field_hook.c), `patch_text`); the line's text
and the scripts' logic stay as they are. Text that names him rightly already (Japanese, a
scripts folder that fixed it) loads untouched. Read from the scripts the port extracts
from the US disc; not yet watched in a run. It is on by default; the launcher's Text fixes
(under Graphics) or `--no-text-fixes` leaves the disc's spelling.
