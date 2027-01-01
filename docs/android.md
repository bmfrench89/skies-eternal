# Android

The game runs on Android as an APK (arm64 only). The first device is an AYN Odin 2
Portal (Snapdragon 8 Gen 2, Adreno 740, 1920x1080 at 60 Hz, built-in controls). The second
is an AYN Odin 3 Portal (2026-12-09: Android 15, a 1080x1920 panel shown as 1920x1080
landscape at 120 Hz, density 369 like the Odin 2's, so the launcher draws at 2x; the built-in
pad reports itself as an "Xbox Wireless Controller"). The intro plays at a steady 30 fps.

## Building and installing

On the Mac (CI builds the same APK in the Build workflow's android-arm64-debug job):

```sh
source ~/projects/android-tools/env.sh     # SDK, NDK 30, JDK 17, Gradle 8.12, rustup
cmake --preset android-arm64-release && cmake --build --preset android-arm64-release
tools/android/pipeline_seed.py install     # the starter shader cache, below
gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=$PWD/build/android-arm64-release
adb install -r platforms/android/app/build/outputs/apk/debug/app-debug.apk
```

The Rust launcher (decision [0055](decisions/0055-launcher-in-rust.md)) was tried on the
Odin 2 Portal (2026-12-22): it draws at 2x, a finger scrolls and flicks the lists, the disc's
file picker opens and cancels, and keys and controller buttons can be changed. `adb shell input
gamepad` doesn't reach the launcher as a controller; `sendevent` on the built-in pad's own
`/dev/input` device does. The D-pad didn't get from the panel to
the list of pages then; it does since, which hasn't been tried there.

The release preset is the one to play: the debug one is too slow for a handheld.
The Android test pass ([android-perf-pass.md](android-perf-pass.md)) replays recorded
sessions on the handhelds in real time and flags stalls, judder and the rest; it takes a
debug APK built on the release preset, as above (only a debuggable build takes a command line
from the intent). The Odin 3 Portal's firmware keeps only error lines from apps in the system log;
`SKIES_LOG_AS_ERROR=1` (`--esa env`) writes the game's whole log at error priority there.
platforms/android/README.md has the toolchain details (NDK, Rust's
`aarch64-linux-android` target, JDK 17, Gradle).

## The disc and the font

Android has no command line, so the game always opens the launcher. There are two ways to
give it the disc and the font. The font is optional: without it the game uses the free
stand-in built in (`assets/font`).

### Choosing the disc

Under Disc & Setup, **Choose file...** opens Android's own file picker (the Storage Access
Framework's ACTION_OPEN_DOCUMENT, through SDL's `SDL_ShowOpenFileDialog`). Pick the disc
image wherever it is: Downloads, a folder on the device, a microSD card. The launcher shows
it by the name the picker gave it, checks that it opens as a GameCube disc ("Aboard: the
disc opens."), and remembers it in `launcher.ini`. The font is chosen the same way.

Nothing is copied. The picker answers with a `content://` address, not a path, and the game
reads the file through it: SDL's `SDL_IOFromFile` asks Android's ContentResolver for a file
descriptor and reads it like any file, and the disc reader (aurora's `aurora_dvd_open`, the
port's own disc-timing pass `skies_dvd_load_layout` in src/sdk/dvd.c, and the font loader)
all open files through SDL. For a file on the device or a microSD card that descriptor is
the real file, so it reads as fast as one copied into the app's folder.

Android lets an app read a picked file only while it runs, unless the app keeps the grant.
`SkiesActivity.onActivityResult` takes each picked file's read grant as a persisted one
(`takePersistableUriPermission`) before SDL passes the answer on, so the disc still opens
after the game is closed and after a reboot. It keeps the newest 100 grants and lets older
ones go (Android allows 128, or 512 from Android 11). The addresses are written to
`launcher.ini` as they are: `content://com.android.externalstorage.documents/document/...`
for a file picked from the device's or a card's folders, and
`content://com.android.providers.downloads.documents/document/raw%3A...` for one picked
under Downloads (the Odin 3, 2026-12-10). Both read the same way.

On the Odin 3 (2026-12-10) a disc picked from Downloads played to the title, was still
chosen after the app was force-stopped (Android kept the grant: `persisted=0x1`), and the
launcher fell back to the app folder's copy once the picked file was moved away. From the
launcher's fade to the SEGA logo took 3.08 to 3.12 s from the picked disc and 3.06 to
3.07 s from the app folder: reading through the picker costs nothing measurable. The
picker sorts Downloads by date, so a disc image dated by its dump tool (1996, say) sits
at the bottom of the list.

If the file goes away (deleted, moved, the card taken out, or its access removed in the
system settings), the launcher says it doesn't open, and falls back to a disc in the app's
folder if there is one. A file kept by a cloud app (Google Drive and the like) may not open:
the disc reader needs to jump around the file, which a download stream can't do. Copy it to
the device first.

### Folders, saves and Dreamcast discs

Everything else is read by path, as on the desktop: a texture pack or lip-sync folder is
thousands of files the game opens by name, Bring saves from Dolphin reads a card by its
extension, and the Dreamcast music import runs dcaudio, a program of its own that is given
paths (and finds a .gdi's track files beside it). Reading those through Android's document
addresses would mean a binder call for every file, so the app asks for **All files access**
instead (`MANAGE_EXTERNAL_STORAGE`; the storage permission on Android 9 and 10), which lets
it read any file on the device and its microSD card by path. The APK isn't on the Play
Store, whose rules would refuse that permission (Endymion, 2026-12-10: not shipping there).

The first time a player presses **Choose folder...** (or **Choose file...** on Bring saves
from Dolphin, or **Import from my Dreamcast discs...**) without it, the launcher opens
Android's settings page for the app, where they turn on "Allow access to manage all files",
and says so on the row. When they come back with it on, the picker opens by itself.

The folder picker is ACTION_OPEN_DOCUMENT_TREE (SDL's folder dialog is not implemented on
Android), started by `SkiesActivity.pickFolder` and read back each frame
(`takePickedFolder`). Its answer, and the file picker's for the files read by path, is
turned back into a path by `SkiesActivity.documentPath`: the storage provider's ids are a
volume and a path (`primary:Textures/Skies` is `/storage/emulated/0/Textures/Skies`,
`1234-ABCD:Skies` is `/storage/1234-ABCD/Skies` on a microSD card), and the Downloads
root's are `raw:` and a path or `msf:` and a media id, looked up in the media store. A
folder in a cloud app has no path; the row says to choose one on the device.

The disc and the font don't need the permission and keep their `content://` addresses.

On the Odin 3 (2026-12-10) the 15,844-file texture pack picked at `/storage/emulated/0/SkiesTextures`
loaded all its replacements, as from the app folder, but the launcher's fade to the SEGA
logo took 4.45 s against about 3.07 s from the app folder: listing that many files goes
through Android's shared-storage layer, where the app's own `Android/data` folder doesn't.
Moving a pack out of `Android/data` is a real copy (12 minutes for 8.2 GB), not a rename.
Turning All files access off again while the app was installed left the pack readable
in that test, so the row's "needs All files access" line is not yet seen working.

### Copying them into the app's folder

The older way still works, and needs no picking: put the disc (and, if you have it, the
font) in the app's own folder on shared storage:

    /storage/emulated/0/Android/data/io.github.itsendymion.skieseternal/files/

(`/sdcard/Android/data/...` is the same place.) When no disc has been chosen, or the chosen
one no longer opens, the launcher takes the first disc image there (.iso, .gcm, .rvz,
.ciso and so on, by name) and `font_western.bin` if it is there (without it the game uses
its built-in font). Copy them in with adb, or with a
computer's USB file transfer; the device's own file manager can't reach `Android/data` on
Android 11 and later.

```sh
adb shell mkdir -p /sdcard/Android/data/io.github.itsendymion.skieseternal/files
adb push "Skies of Arcadia Legends (USA).rvz" font_western.bin /sdcard/Android/data/io.github.itsendymion.skieseternal/files/
```

The folder is the port's own folder on Android (`skies_user_folder`,
src/host/user_folder.c), so it also holds what that folder holds on the desktop:
`launcher.ini`, `scripts/` (the enemy scripts and `mods/`), the memory card
(`USA/Card A`, where save files go too), and aurora's controller map. A save copied
from the Mac's `~/Library/Application Support/Skies Eternal/USA/Card A` plays on the
handheld. Uninstalling the app deletes the folder.

Three optional folders are found the same way when copied in under these names, and
switched on the first time (the launcher's switch turns them off again):

| Folder | Launcher option | Flag |
|---|---|---|
| `textures/` | Texture pack | `--textures` |
| `lipsync/` | Lip sync | `--lip-sync` |
| `dcmusic/` | Dreamcast soundtrack | `--dreamcast-music` |
| `dctextures/` | Dreamcast textures | `--dreamcast-textures` |

The launcher can also make `dcmusic/` on the handheld: copy the Skies of Arcadia
Dreamcast discs into the app's folder (`.chd` files, or each `.gdi` with its tracks in a
folder of its own) and press **Import the Dreamcast music** under Sound
([launcher.md](launcher.md), "The Dreamcast soundtrack's import"). It runs dcaudio, which
the APK carries as `libdcaudio.so` (packaged unpacked, so it can be run), on four cores;
its licence and source archive are in the APK's `assets/licenses/`.

Saves from the Mac go in `USA/Card A/` (the `.gci` files of a play card's `USA/Card A`,
for instance `~/projects/skies-play/card`).

## Controls

The built-in controls are an Xbox-style pad to SDL, mapped as on the desktop: A, B, X,
Y by position (the bottom face button is the GameCube's A), the analog triggers are L
and R, R1 is Z, Start is Start. Save anywhere is L+R+Z.

A phone or a tablet with no controller plays with the touch controls, a GameCube pad drawn over
the game ([controls.md](controls.md#touch-controls)). They show when the game starts with no
controller connected, hide as soon as a controller or keyboard is used (so the handhelds' own
controls put them away at the first press) and come back at a touch.

## The launcher on a handheld

The launcher is laid out for a 1280x720 window. On a screen whose system asks for bigger
things (Android's density: 2.31 on the Odin 2's 7-inch screen) it grows to fill the
window and up to a third past that, never past what the system asks
(`Scale::for_window`, src/launcher/src/screen/look.rs): 2x on the Odin 2. Past the fit it lays out compact (a
smaller logo and footer, the panel the full width), as if the window were 960x540. A
desktop monitor asks for 1, so a desktop window keeps its size. The game starts full
screen on Android, hiding the status and navigation bars; in a window the Odin 2 gave
1920x970. `tools/launcher/preview.py --size 1920x1080 --scale 1 "odin:deck=0,ui=2"` draws
it as the handheld shows it. (1.5x, the plain fit, was still hard to read in the hand.)

Touch: aurora turns SDL's touch-to-mouse events off, so the launcher takes the finger
events itself. A tap clicks where the finger lifts. A finger that travels more than
about 10 points drags what is under it one to one, and a flick keeps the list gliding
and slowing as a phone's does (a touch stops it without clicking). A finger on the
scrollbar, or within about a thumb's width to its left, holds the scrollbar: the grab
jumps under the finger and follows it. On a handheld the bar is drawn 18 points wide
instead of 12. The built-in controls work too: the D-pad moves between the options
and A presses.

## Full screen

The game runs full screen on Android with the status and navigation bars hidden (SDL's
immersive mode; a swipe from an edge shows them for a few seconds). SDL hides them once, when
the game's window goes full screen, and again only after the system says they came back.
`SkiesActivity` also asks again whenever its window gains focus or the activity resumes, and
one and five seconds after gaining focus checks that the bars obeyed (a bar can come back
late). If they didn't, it hides them once more and adds a line to `system-bars.txt` in the
app's folder (`/sdcard/Android/data/io.github.itsendymion.skieseternal/files`, reachable over
USB or adb), each distinct line once a run. The line records which bars showed and the size
of each (left/top/right/bottom pixels); whether a keyboard was up and its inset; the default
input method and whether one is active or taking text; the hidden secure settings
`nav_bar_force_visible` and `navigation_mode` (`unset` when absent, `unreadable` when the app
may not read them); the window's flags; multi-window mode; the display; and what started the
game. Android forces the bars on over an app's request while a split-screen or freeform window
is visible. Android 13 (`InsetsPolicy.getNavControlTarget`) forces the navigation bar alone on
while the display's keyboard window is visible (unless the bar is set to hide for it), while
"force show navigation bar" (`nav_bar_force_visible`) is on, or while a remote insets
controller holds the bars.

This came from an AYN Thor Pro started from the Cocoon frontend (itsendymion/skies-eternal
issue 1, 2026-12-17): both bars stayed drawn as opaque black bands over the game's full-size
window when it was started from Cocoon's app list, but not from the installer's Open button.
Later the reporter found that a swipe toggles the status bar but the navigation bar stays,
which points at Android forcing the navigation bar (a keyboard window visible, such as the
stock Thor keyboard's, or the force-visible setting) rather than the game failing to ask; the
fuller log line is for telling those apart.
The Odin 3 Portal didn't reproduce it, from Cocoon's app list, with a simulated second
screen holding focus, or with Cocoon as home. With the re-hide in place the Odin 3 behaves as
before (2026-12-17): full screen from the installer and from Cocoon, a bottom swipe shows the
bars for two seconds and the Home gesture still works, the bars hide again after the file and
folder pickers, the notification shade and a return from Recents, and system-bars.txt stays
absent.

## The starter shader cache

Aurora skips a draw whose pipeline is still compiling, and a new install has none
compiled, so the first time each scene plays things appear late: on the Odin 3's first run
of the intro (2026-12-09) Endymion saw "a lot of stuff pop into existence". Recorded with the
cache emptied and again with it filled, the filled runs match frame for frame, and the
empty one draws the fortress's searchlights about half a second late
(the development notes, "A new install has no shader pipelines").

Aurora merges `initial_pipeline_cache.db` into its cache at startup and compiles every
config in it in the background, the earliest used first. It opens the file through SDL by
a relative name, which on Android reads the APK's assets, so no code is needed. The configs
are pipeline state, not compiled shaders, so one cache serves every GPU, and the desktop
downloads ship the same file. On the Odin 3 the
launcher's footer counts them down ("The crew is caulking the hull") in about a minute, and a
fresh install's intro then draws everything on time.

The seed is committed as `assets/starter_pipeline_cache.db` (decision
[0052](decisions/0052-starter-shader-cache.md)), so the release APK, which GitHub's runners
build, ships it too: the first release without it drew the same pop-in on an AYN Thor
(issue 1). `tools/android/pipeline_seed.py install` copies it into
`build/<preset>/android/assets/`, where Gradle packages it; both workflows run it before
packaging. It holds only the configs of the aurora it was made for, so when aurora changes
`GXPipelineConfigVersion` or `ClearPipelineConfigVersion`, `pipeline_seed.py check` (in
`tools/checks.sh`, and inside `install`) fails. To make a new one, play the intro and a few
areas, a battle and the world map on the Mac's build of the new aurora (cel shading and bump
mapping on for a while too, since they add configs), and the intro on an Android device with
a default launcher.ini and with cel shading on, and pull its `files/pipeline_cache.db` (with
`-wal` and `-shm`) through `run-as`. Then run `pipeline_seed.py refresh --from <Mac's cache>
--from <device's> --first <new player's>` (the Mac's is `~/Library/Application Support/Skies Eternal/pipeline_cache.db`,
the default with no `--from`), which reads them without writing and merges them, and commit
the result. `--first` is a cache that has only played the opening, a sail and a first battle, with the look
options on and another with them off: its configs go in front, so they are ready when a new player gets there. `refresh` keeps only the current versions'
rows, turns the frame each config was first used at into its rank, and rebuilds the file.
`write` puts the Mac's own cache straight into a build instead, to try configs before
committing them.

Tested on the Odin 3 (2026-12-17) with an APK built the way CI builds it. With the Mac's 5,745
configs alone, a fresh install's intro matched a warm run within two frames everywhere but the
fortress searchlights, about 9 frames late (15 with no seed): the device had used configs the
Mac never drew, under Android's settings (merge draws, bloom, 120 fps). Its cache after three
intros (default settings, Endymion's with cel shading off, and on) held 133 more, and with the
merged 5,878 the fresh install's searchlights appear on the same frame as the warm run's
(81.40 s); the footer's countdown takes 65 to 70 s. With cel shading on the seed doesn't help
the intro: the game compiles every pipeline again for that render layout after Set Sail.

What the device compiles is kept in the app's private files (`dawn_cache.db`), so this happens
once per install, and once more for each graphics option that changes what the scene is drawn
into (cel shading adds a normal buffer). An entry stays until 30 launches have gone by without
using it. Dawn or the GPU driver changing empties it.

## The log and crash reports

Until 2.3 the Android build wrote only to the system's log, which a player can't get at without a
bug report of the whole device (the crash after Bleigock, 2027-01-01). Now the app's folder holds:

| File | What it is |
|---|---|
| `skies-eternal.log` | this run (src/host/log.c) |
| `skies-eternal.previous.log` | the run before it: after a crash and a new start, the one that crashed |
| `skies-eternal-crash.txt` | the last crash in native code, until the next one (src/host/crash_report_android.c): the signal, the thread, the stack, the registers and the last 12 KB of the log before it |

A crash's report goes at the end of its run's log too. The signal then goes on to Android's own
handler, so the tombstone and the system's dialog are as before.

**Sharing.** The launcher's What's new deck has **Share the log** (Android only). It makes one text
file of the three, with the app's version, the device's model, Android's version and the memory, and
Android's own record of how the last eight runs ended (`getHistoricalProcessExitReasons`, Android 11
and later): that is the only word of a run Android killed, for memory say, which leaves no signal to
catch. It then opens Android's share sheet (`LogShare`, also the provider the chosen app reads the
file through). Nothing is sent before the player picks an app and sends it there; the app has no
network permission.

**What it leaves out.** Every line is cleaned as it is written (src/host/log_private.h): a path on
the device's storage or a microSD card keeps only its file name, a picked file's address only its
extension. The names of files the player gave the game (a disc image, a mod) stay. What a library
prints to stderr by itself isn't cleaned.

**Reading a stack.** `libmain.so+0x...` is an address in that build's library. The APK's library
has the functions' names, and the build directory's `android/libmain.so` the lines too; the report's
build id says which build it is (`llvm-readelf -n`):

```sh
unzip -o skies-eternal-<version>-android-arm64.apk lib/arm64-v8a/libmain.so
llvm-symbolizer --obj=lib/arm64-v8a/libmain.so 0x1234567 0x89abcd
```

`#00` is where it crashed. `#01` is the link register: the caller when `#00` calls nothing itself,
otherwise it may be an address in `#00`'s own function. From `#01` on they are the calls' own
addresses, as in Android's tombstones, not the ones they return to: after `abort()`, which never
returns, that one is in the next function (Odin 2, 2027-01-01). The walk ends where Android's own
Java frames begin, and a stack overflow's shows the innermost 64 frames. Other libraries' offsets are into their files.

## Defaults

The launcher starts with widescreen on (the screen is 16:9 and the game fills it).
Smooth motion stays at 30 until it has been measured on a device.

Fewer draws (`--merge-draws`) is on by default (2026-12-17), in the game itself rather than
only in the launcher, because RecompLauncher can start the game without ours:
`--no-merge-draws` turns it off, and the launcher passes that when its toggle is off. On a
tile-based GPU every draw is paid for in each bin, and without it smooth motion couldn't keep
up on the Odin 2 ([fps.md](fps.md)); a player on an AYN Thor reported stutter and crackling
sound at 60 (itsendymion/skies-eternal#1). Scripted runs (`tools/android/bench.py`) merge too
unless given `--no-merge-draws`.

With smooth motion on, the game asks Android to show it at the chosen rate
(`ANativeWindow_setFrameRate`; the Odin 2 Portal's panel stays at 120 Hz, and Android then shows the
game's pictures every other refresh for `--fps 60`), and
where Android takes the request, each in-between picture is blended by the refresh it is
shown in rather than by when it was made (2026-12-17, [fps.md](fps.md) "Displays and
machines"). On Alfonso's bridge a tick's own work took 17 ms on the Odin 2 before its
in-between picture could start, which made motion step unevenly at 60 though every picture was
shown on time (the AYN Thor Pro's stutter in itsendymion/skies-eternal#1).

## App icon

The icon is the launcher's ship (`ship()` in src/launcher/src/screen/sky.rs), drawn at the same
coordinates as vectors by `tools/android/app_icon.py`, so the two stay one ship. It is
an adaptive icon (`res/mipmap-anydpi-v26`): a background layer, the ship as the
foreground layer, and a one-colour monochrome layer that Android 13's themed icons tint
(the trim is a gap through the hull, the portholes and the cabin lamp are holes, the
wing is drawn at half strength). The legacy PNGs in `res/mipmap-*dpi` are the same
layers flattened at 48 dp for launchers older than adaptive icons; at minSdk 28 every
device takes the adaptive one, so they are only a fallback.

The script holds five looks: `sky` (the launcher's morning sky and cloud sea), `sunset`
(the ship crossing a low sun), `spyglass` (the launcher's navy panel and gold rim
around a round window on the sky), `moon` (the sunset with a bigger moon and the ship
rimmed in navy) and `moonlit` (a night sky with stars, a big gold moon behind the whole
ship, the ship rimmed in navy so its pale sails stand out from the moon). The app uses
`moonlit` (Endymion's pick, 2026-11-24). The resources are generated:
change the script and rerun it rather than editing them.

```sh
pip install cairosvg pillow
python3 tools/android/app_icon.py write [--variant sky|sunset|spyglass|moon|moonlit]
python3 tools/android/app_icon.py preview      # build/app-icon/icon-*.png: masks, sizes, themed
```
