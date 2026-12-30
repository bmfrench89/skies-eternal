# The Windows download

The port ships for Windows as a zip holding one folder, `SkiesEternal/`, for 64-bit
Windows 10 (1903 and later) and 11, on a processor with AVX2 and FMA (most from 2013 on). The player unzips it anywhere and double-clicks
`skies-eternal.exe`; the launcher opens. There is no installer and nothing is signed.
`platforms/windows/README.txt` is the player's guide; this page is the maintainer's.
Decision [0039](decisions/0039-windows-zip.md).

## Building it

The project has no Windows machine: the download is built in CI. Run the Build workflow
by hand (Actions > Build > Run workflow) with **Also build the Windows download** ticked;
the `windows-x64-release` job uploads `skies-eternal-windows-x64` (the zip) and
`skies-eternal-windows-x64-pdb` (the debug information, for crash reports). It takes
about 20 minutes on `windows-latest`, billed at twice Linux's rate.

On a Windows PC, from a Visual Studio developer prompt (x64), with CMake 3.25+, Ninja,
LLVM's clang-cl and Python 3.10+:

```bat
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release
python platforms\windows\package.py build\windows-x64-release dist [version]
```

`package.py` writes `dist\skies-eternal-<version>-windows-x64.zip` and, beside it,
`skies-eternal-<version>-windows-x64-portable.zip` (the same files, keeping saves and settings in
their own folder: [portable.md](portable.md)) and `skies-eternal-<version>-windows-x64-debug-pdb.zip`.
The version defaults to `git describe`.

### Checking the sources from a cloud session

A cloud session can't run the Windows build (aurora's downloads and Microsoft's SDK are
out of its reach), but clang with mingw-w64's headers compiles every source of it, which
finds the POSIX-only includes and the like before CI does. It needs aurora's fetched
dependencies cloned by hand (`FETCHCONTENT_SOURCE_DIR_*`), pkg-config off, and shims for
the headers mingw names in lower case (`Windows.h`, `Wbemidl.h`) and for
`SetThreadDescription`; it compiles everything and runs the port's link step, but the
final link fails on Dawn's MSVC C++ symbols, so its .exe never exists. The first build
for the release (2026-12-08) found three graphics sources that included `dlfcn.h` and
`execinfo.h` for their debug backtraces, and dcaudio including `shellapi.h` before
`windows.h`.

## What is in the zip

```
SkiesEternal/
  skies-eternal.exe       the game; with no --disc it opens the launcher
  skies-eternal.sym       its function names, for the crash report ("When it crashes")
  SDL3.dll, webgpu_dawn.dll, nod.dll
  dxcompiler.dll, dxil.dll  the shader compiler Dawn's Direct3D 12 backend loads by name
  vcruntime140*.dll, msvcp140*.dll   the Visual C++ runtime, app-local
  dcaudio.exe             the Dreamcast music importer (GPLv3), and dcaudio-source.tar.gz
  initial_pipeline_cache.db   the starter shader list (decision 0052)
  README.txt              platforms/windows/README.txt, with Windows line endings
  licenses/
```

`package.py` takes the DLLs by following imports: the .exe's, dcaudio's and those of each
DLL it takes (import and delay-load tables, read from the files themselves, so it runs
on any system). A DLL found beside the game in the build goes in; the Visual C++ runtime
comes from Visual Studio's redistributable folder (`VCToolsRedistDir`, which the
developer prompt sets, or `--crt-dir`); a DLL that is part of Windows stays out; any
other stops the packing. Dawn opens `dxcompiler.dll` and `dxil.dll` with `LoadLibrary`,
so they go in by name. The build directory itself runs too: `aurora_copy_runtime_dlls`
copies SDL3, Dawn, nod and the shader compiler beside the .exe after each link.

The licences are the port's own (`LICENSE`, MIT, as `skies-eternal-MIT.txt`), the other
platforms' (the launcher's typefaces, aurora, Lua, everything in the build's `_deps`, SDL
from its prebuilt package, `platforms/linux/licenses` for Dawn, nod and SPIRV-Tools) plus `platforms/windows/licenses`: the DirectX Shader
Compiler's (LLVM and MIT for `dxcompiler.dll`, Microsoft's terms for `dxil.dll`), taken
from its v1.8.2505.1 release on 2026-12-08.

## The .exe

- **A GUI program** (`WIN32_EXECUTABLE`): a double-click opens no console. SDL's
  `SDL_main.h` (in aurora's `main.cpp`) provides the `WinMain` that calls the game's
  `main`, with UTF-8 arguments.
- **The log** goes to `skies-eternal.log` in `%APPDATA%\Skies Eternal` when the program
  has no console stream (`skies_log_to_file_without_console`, `src/host/log.c`): each
  start keeps the last session's as `skies-eternal.previous.log`; a soft reset, which
  starts the program again, appends to the same session's log (`SKIES_LOG_CONTINUES`).
  That start goes through `skies_replace_process` (`src/host/replace_process.cpp`), which
  quotes the arguments; the runtime's `_execv` doesn't.
  Redirected from a console (`skies-eternal.exe > log.txt 2>&1`), the output goes there
  instead.
- **Built for x86-64-v3** (`SKIES_CPU` in both Windows presets, decision
  [0050](decisions/0050-windows-x86-64-v3.md)), so it computes as the Mac and Steam Deck
  builds do. On a processor without AVX2, FMA or BMI2, `src/host/cpu_check.c` shows a
  message and ends the program before any C++ constructor runs; `SKIES_CPU_TEST=old`
  shows it on any PC.
- **Resources** (`platforms/windows/skies-eternal.rc.in`, filled in by CMake): the icon
  as resource 1, which Explorer shows and SDL takes for the window and the taskbar, and
  the version information. `FileVersion` and `ProductVersion` are `git describe`'s; the
  numeric version is a tag's numbers (0.0.0 untagged) and the commit count, as the Mac
  app's `CFBundleVersion`. `CompanyName` is Endymion (itsendymion), the release's
  pseudonym.
- **The manifest** (`platforms/windows/skies-eternal.manifest`, embedded by the linker):
  `activeCodePage` UTF-8, so `fopen` and the rest of the C library take the UTF-8 paths
  SDL and the launcher hand them (a user folder such as `C:\Users\José` otherwise fails
  to open under a Western code page); `longPathAware`; PerMonitorV2 DPI awareness, which
  SDL 3 sets anyway; Common Controls 6 for SDL's message boxes.

## When it crashes

A hard crash ends a GUI program without a word in its log: the first player report
(1.0.0, 2026-12-11, an RTX 3050 laptop on Direct3D 12) was a black window, a crash about
30 seconds later and a log that simply stopped after the title's second model file. So
the Windows build reports for itself (`src/host/crash_report.c`):

- **An unhandled exception** (an access violation, a stack overflow, a fail-fast) logs a
  `[FATAL: skies::crash]` line with the exception, where it happened as module+offset,
  which thread and how many frames in, the address an access violation touched, and the
  thread's stack, one module+offset a line. It then writes `skies-eternal.dmp`, a small
  minidump (threads, stacks, modules), beside the log, and lets Windows Error Reporting
  have the exception as before.
- **abort()** (an assert, a FATAL line, `std::terminate`) logs the stack it came from.
- **`skies-eternal-crash.txt`**, in the same folder, gets either of those two reports as
  well, with the version, the Windows version (and Wine's, where Wine runs the game) and
  the time. It is written whatever the log is: a program that starts the game with its
  output taken leaves no `skies-eternal.log`, and the report used to go only where that
  output went. It holds no folder, no user name and none of the log's other lines, so a
  player can post it as it is; keep it so (`report_log_only` is for a line with a path).
  Each line is written as it is made and the .dmp comes last, so a report cut short keeps
  what it had. The next crash replaces it.
- **A stall**: once the game starts, a watchdog thread logs the game thread's stack when
  no frame has ended (VIWaitForRetrace) for 10 seconds, again at 30 and 60, and for the
  first two minutes a line every 10 seconds with the frames so far, so a black window
  says whether the game is running behind it.
- The process's standard handles point at the log too (append-only), so what writes to
  them rather than to the C library's streams (a Rust panic in `nod.dll`) lands there.

Frames in the game's .exe carry the function's name: the link writes a map
(`/MAP`), and `package.py` turns it into `skies-eternal.sym` in the zip, one "RVA name"
line per function, which the report reads. The offsets are from each module's image
base. For file and line, with the build's
`skies-eternal-<version>-windows-x64-debug-pdb.zip` unpacked beside its `skies-eternal.exe`:

```
llvm-symbolizer --relative-address --obj=skies-eternal.exe 0x1234AB 0x56CD10
```

or open the .dmp in Visual Studio or WinDbg with the .pdb on the symbol path. The Build
workflow's Windows job runs the packed .exe with `SKIES_CRASH_TEST=crash`, `abort` and
`stall` and checks each report reaches the log and `skies-eternal-crash.txt`.

How it came about (2026-12-29): a player ran the portable version on a PS5 through Playden,
which has a port of Wine, and a crash on every save left no log and an empty .dmp. A small
program with the same crash code under Wine 9 in a cloud session shows the missing log:
Wine hands the program its output streams, so `skies_log_to_file_without_console` leaves
them alone. The empty .dmp did not happen there (Wine wrote a whole one). The same test
found that a crash with the output sent to `NUL` or a terminal left nothing at all: the
console's own SIGSEGV handler (`log.c`) took the crash first. Windows no longer sets it.
Under Wine a stack overflow still ends the program without a report, before and after.
The real .exe, ordinary and portable, wrote the file on Windows 10.0.26100 for a crash, an
abort and a crash after a stall (Build workflow, 2026-12-30).

The crash itself was the time zone: opening the save menu dates the save, aurora asked
`std::chrono::current_zone()`, and that throws where the system's `icu.dll` is a stub, as in
Wine. Windows now takes local time from `localtime_s` (aurora's `lib/dolphin/os/OSTime.cpp`;
the development notes have the case). The Build workflow's Windows job fails if
`current_zone` is linked into the .exe again.

A player can also find a crash in Windows' own log, which names the faulting module and
offset even for builds without these reports:

```
Get-WinEvent -FilterHashtable @{LogName='Application'; Id=1000} -MaxEvents 5 | ? Message -like '*skies-eternal*' | fl TimeCreated, Message
```

## The icon

`tools/android/app_icon.py windows` draws `platforms/windows/skies-eternal.ico` from the
launcher's ship, the same rounded square as the Linux desktop icons, at 16 to 256 pixels.

## Unsigned

The download carries no Authenticode signature: a code-signing certificate names its
holder, and the release goes out under a pseudonym. SmartScreen shows "Windows protected
your PC" on the first start of a downloaded copy until the file builds a reputation; the
README walks through More info > Run anyway.

## Privacy

`package.py` fails if any file in the zip holds the build machine's home folder, user
name or git `user.name`/`user.email`, or a line of `SKIES_PRIVATE_PATTERNS`. In CI it
checks only `SKIES_PRIVATE_PATTERNS`, since GitHub's runner is nobody's. It counts but
allows the CI checkout's paths in the game (`D:\a\...`, from asserts' `__FILE__`) and
the paths the prebuilt Dawn and nod keep from their own builders.

## Testing without a Windows PC

The CI runner is a Windows machine with a desktop, so the download can be tried there:
unzip it, start `skies-eternal.exe` with `Start-Process`, wait, capture the screen with
`System.Drawing` and print `%APPDATA%\Skies Eternal\skies-eternal.log`. Artifacts can't
be downloaded from a cloud session, so the first test (2026-12-08, on a branch of its own)
printed the screenshot into the job's log as base64. On Windows build 26100 with no GPU,
Dawn took Direct3D 12 on the Microsoft Basic Render Driver (WARP), the launcher opened in
a window titled Skies Eternal with the ship in the taskbar and no console window, and the
log went to the file. There is no disc there, so the game itself waits for a tester.

Wine 9 in a cloud session needs a clean environment (`env -i`; the session's own makes it
abort at start-up) and finds Mesa's lavapipe through winevulkan, but aurora ignores CPU
adapters, so it is no substitute.
