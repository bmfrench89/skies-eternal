# Restorations

What the Dreamcast game showed and Skies of Arcadia Legends changed, put back. Each is off
until asked for: `--cigar`, and `--dreamcast-textures <dir>` for the pictures, which the
port makes from the player's own Dreamcast discs. The launcher has both under Graphics.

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
the 26,456 names the US GameCube disc and the Japanese Dreamcast discs share, two groups are
worth having:

- **Originals**: pictures Legends painted over. Vigoro's bare chest got an undershirt,
  Belleza's dancer's costume a strap, faces lost the flush of drink, wine and spirits turned
  blue and green, two men lost the cigar from the corner of the mouth, and the coffin icon in
  `battle/pcwindow.mld` its cross. The list is `originals[]` in
  [dreamcast_textures.cpp](../src/features/restorations/dreamcast_textures.cpp), made by
  comparing every pair and looking at those that differ. Copies Legends left alone are
  skipped. 26 files from the US disc.
- **Full size**: textures the GameCube has at a smaller size, most of them battle effects. 3,998 files from the US disc.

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
`originals/`, `full-size/` (PNGs under Dolphin's names, [texture-packs.md](texture-packs.md))
and `contents.txt`, which says what each file is.

The pairing goes by file and name, then, for a full-size one, by whether the two look alike
shrunk to 16x16, since a name is sometimes used again for another picture.

### Playing with them

`--dreamcast-textures <dir>` loads both groups, `--dreamcast-textures-use originals` or
`full-size` one. They mix with `--textures`: an original shows over a pack's repaint of the
changed picture, and a pack's picture over a full-size one. The HD pack
of 2026-12 (hd-pack-play-3) has 23 of the 26 originals and 143 of the 3,998 full-size ones,
so nearly all the effects are ones it lacks.

### Checked

On the Mac, 2026-12-15, with the US disc and the Japanese Dreamcast discs: Vigoro's cell
(`me116a`), Belleza at the Temple of Pyrynn (`me109a`), the drunk sailors (`me242a`) and
Pyrun and Electrulen in the deck battle of session 35, each run with and without. The originals fit the
GameCube's models in those scenes. The other originals, other GameCube regions and Western
Dreamcast discs have not been tried.
