# 0062: A portable Windows download

Status: accepted (2026-12-28)

A player asked for a Skies Eternal that keeps its settings out of AppData. Endymion wants a
separate portable version: not an installer, and no batch file for players to run.

**Decision:**

1. **A second zip, `…-windows-x64-portable.zip`**, made by `platforms/windows/package.py` from the
   same build in the same run, so a release needs nothing more.
2. **The same program, told by a file.** `portable.txt` beside `skies-eternal.exe` makes
   `userdata/` there the port's own folder. A second build would differ in one string, take
   another CI run and need testing apart.
3. **`userdata/`, not the program's folder itself**, so an update can be unzipped over it and a
   player can see what is theirs.
4. **It stops rather than use AppData** when its folder can't be written to: a player who chose it
   would look for the saves beside the game.
5. **Paths inside the folder are saved from `{game}/`** in `launcher.ini`, so the folder can move.

The ordinary download is unchanged (decision [0039](0039-windows-zip.md)).
[portable.md](../portable.md) has the details.
