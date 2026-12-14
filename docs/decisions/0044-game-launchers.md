# 0044: List the port on RecompLauncher and Quiver Launcher

Status: proposed (Endymion asked for the listings with the next major release, 2026-12-13;
nothing is submitted until he says so)

RecompLauncher and Quiver Launcher install, update and start community ports from their
GitHub releases, and set them up from the player's own copy of the game. Endymion wants
Skies Eternal on both from the next major release.

**Decision:** every release carries what both read, and the port behaves the way they
expect when they start it ([launchers.md](../launchers.md)):

1. **`recomplauncher.json`** at the top of the repository, copied by the packaging scripts
   into the Windows zip, the Linux tarball and a new Mac zip, beside the program. It asks
   for the disc (checked by its ID, GEAE8P) and, optionally, the console's font; starts the
   game with `--launcher --play --disc=… --font=…`; names the saves (the memory card's
   folder and launcher.ini); shows the launcher's main options as settings, written to
   launcher.ini; and gives the mods folder a button. Quiver reads the same file, so there
   is one source for both.
2. **`--play`**: the port's own launcher with its saved settings and without its window, so
   the launchers' Play goes straight to the title and the options chosen in either place
   apply. Shift or Select still bring the window; Quiver's "open the app's own launcher"
   drops the flag and shows it.
3. **`RECOMPLAUNCHER_DATA` is the port's own folder** when a launcher sets it, and aurora's
   caches go in its `cache/`. Both launchers keep, back up and remove the game as its
   folder; RecompLauncher sends back a port that writes outside it. Without the variable
   nothing changes. A player moving to a launcher copies their memory card folder over once.
4. **Release file names the launchers can't mistake for the game:** the debug information
   is `…-debug-pdb.zip` and `…-debug.dSYM.zip` (Quiver took a `.dSYM.zip` for the Mac's game,
   and RecompLauncher would have too), and the Mac gets a `.zip` of the app beside the DMG,
   which both prefer to a disk image.

**Why the port's own launcher stays in charge of the settings:** the launchers can edit an
INI file, and launcher.ini already is one (`id = value`). Writing the same keys keeps one
set of settings whichever window the player uses, where command-line settings in
`recomplauncher.json` would have overridden launcher.ini on every start and locked its
rows.

**Not decided here:** the submissions themselves (Endymion's accounts, his go-ahead), the
Quiver form's question on AI use, the RecompLauncher badge in the public README (after it is
listed), Redump sizes and CRC32s for the verified-dump badge, and an AppImage.
