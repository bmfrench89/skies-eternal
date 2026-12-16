# 0051: The Dreamcast's textures, from the player's own discs

Status: accepted (2026-12-15)

Legends painted over some of the Dreamcast's pictures and shrank most of its battle effects
([restorations.md](../restorations.md)). Endymion asked for both back as features of 1.4, the
larger textures being the less exciting part beside the HD packs there are.

**Decision.**

1. **Nothing from a disc ships, hashes included.** A texture pack's file names are hashes of
   the GameCube's textures, so a table of them would be derived from a disc. The import
   reads the player's own GameCube disc for them instead, which also makes the names right
   for whichever release they have. What is committed is the list of names of the pictures
   Legends changed.
2. **dcaudio reads the Dreamcast discs, the game does the rest.** The disc reader is already
   in that program, which is GPLv3 and separate (decision [0018](0018-dreamcast-music.md)).
   It copies pictures without decoding them. The game decodes both consoles' textures,
   pairs them and writes PNGs, in code of its own.
3. **The result is a texture pack**, loaded through the same path, in two folders with
   different priorities. The originals go above the player's pack, whose repaint is of the
   changed picture. The full-size ones go below it, since a repaint is sharper still.
4. **Off by default**, as is Gilder's cigar, which is a script change and needs no Dreamcast
   disc.

Costs: an original is a 64x64 or 128x128 picture, so among an HD pack's it looks soft. The
full-size textures take more memory than the GameCube's.
