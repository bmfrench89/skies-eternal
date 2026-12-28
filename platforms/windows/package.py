#!/usr/bin/env python3
"""Packs a Windows build into the download players unzip (docs/windows.md):

    python platforms/windows/package.py <build dir> <out dir> [version]

    cmake --preset windows-x64-release && cmake --build --preset windows-x64-release
    python platforms/windows/package.py build/windows-x64-release dist

Writes <out dir>/skies-eternal-<version>-windows-x64.zip, holding one folder,
SkiesEternal/: the game (skies-eternal.exe, with the ship icon, its version and its
manifest built in) and the DLLs it loads (SDL3, Dawn and the shader compiler Dawn's
Direct3D 12 backend opens, nod, and the Visual C++ runtime, app-local, so no
redistributable needs installing), the player's README, recomplauncher.json (which game
launchers read: docs/launchers.md), the licences of what is built in,
and dcaudio, the Dreamcast music importer the launcher runs (a GPLv3 program of its own,
with its source archive). Beside it goes the portable download, skies-eternal-<version>-windows-x64-portable.zip: the
same files with portable.txt, which has the game keep its saves and settings in its own
folder (docs/portable.md). The debug information stays beside the archives, as
skies-eternal-<version>-windows-x64-debug-pdb.zip, for crash reports ("debug" in the name
keeps game launchers from taking it for the game). Nothing from a disc goes
in: the player brings the disc (and, if they have it, the console's font). Nothing is signed.

Stops when the game or a DLL beside it needs a DLL that is neither in the folder nor part
of Windows, and when a file names the build machine's user (its home folder, user name or
git identity, and whatever SKIES_PRIVATE_PATTERNS lists, one per line).

Runs wherever Python does, so a cross-built folder can be packed on Linux; the Visual C++
runtime then comes from --crt-dir.
"""

import argparse
import glob
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

# DLLs every Windows 10 and 11 has, which the game, SDL, Dawn and nod import. On Windows
# anything in System32 that isn't the Visual C++ runtime counts too.
SYSTEM_DLLS = {
    "advapi32.dll", "bcrypt.dll", "bcryptprimitives.dll", "cfgmgr32.dll", "comctl32.dll",
    "comdlg32.dll", "crypt32.dll", "d3d11.dll", "d3d12.dll", "d3dcompiler_47.dll",
    "dbghelp.dll", "dwmapi.dll", "dxgi.dll", "gdi32.dll", "hid.dll", "imm32.dll",
    "kernel32.dll", "msvcrt.dll", "ncrypt.dll", "ntdll.dll", "ole32.dll", "oleaut32.dll",
    "powrprof.dll", "rpcrt4.dll", "secur32.dll", "setupapi.dll", "shell32.dll",
    "shlwapi.dll", "ucrtbase.dll", "user32.dll", "userenv.dll", "uxtheme.dll",
    "version.dll", "winmm.dll", "ws2_32.dll", "xinput1_4.dll", "dinput8.dll",
    "synchronization.dll", "wbemuuid.dll", "propsys.dll", "mfplat.dll", "avrt.dll",
    "dsound.dll", "mmdevapi.dll", "opengl32.dll", "vulkan-1.dll", "dxcore.dll",
    "gameinput.dll", "iphlpapi.dll", "netapi32.dll", "wtsapi32.dll", "psapi.dll",
}
# The Visual C++ runtime, copied in from Visual Studio's redistributable folder.
CRT = re.compile(r"^(vcruntime140(_1)?|msvcp140(_\d|_atomic_wait|_codecvt_ids)?|concrt140|vccorlib140)\.dll$", re.I)


def pe_imports(path):
    """The DLL names a PE file imports (its import and delay-load tables)."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] != b"MZ":
        raise ValueError(f"{path} is not a PE file")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError(f"{path} is not a PE file")
    sections_count = struct.unpack_from("<H", data, pe + 6)[0]
    optional_size = struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    magic = struct.unpack_from("<H", data, optional)[0]
    directories = optional + (112 if magic == 0x20B else 96)
    sections = []
    table = optional + optional_size
    for i in range(sections_count):
        at = table + 40 * i
        virtual_size, virtual_address, raw_size, raw_pointer = struct.unpack_from("<IIII", data, at + 8)
        sections.append((virtual_address, max(virtual_size, raw_size), raw_pointer))

    def offset(rva):
        for address, size, raw in sections:
            if address <= rva < address + size:
                return raw + rva - address
        raise ValueError(f"{path}: RVA {rva:#x} is in no section")

    def name_at(rva):
        at = offset(rva)
        return data[at:data.index(b"\0", at)].decode("ascii", "replace")

    names = []
    for directory, entry_size, name_field in ((1, 20, 12), (13, 32, 4)):  # imports, delay-load
        rva, size = struct.unpack_from("<II", data, directories + 8 * directory)
        if rva == 0 or size == 0:
            continue
        at = offset(rva)
        while True:
            entry = data[at:at + entry_size]
            if len(entry) < entry_size or entry == b"\0" * entry_size:
                break
            names.append(name_at(struct.unpack_from("<I", entry, name_field)[0]))
            at += entry_size
    return names


def is_system(name):
    lower = name.lower()
    if lower.startswith(("api-ms-win-", "ext-ms-")) or lower in SYSTEM_DLLS:
        return True
    if os.name == "nt" and not CRT.match(name):
        return os.path.exists(os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", name))
    return False


def crt_folder(given):
    """Visual Studio's x64 CRT redistributable folder (VCToolsRedistDir, which vcvars sets)."""
    if given:
        return given
    redist = os.environ.get("VCToolsRedistDir")
    if redist:
        found = sorted(glob.glob(os.path.join(redist, "x64", "Microsoft.VC*.CRT")))
        if found:
            return found[-1]
    return None


def git(*args):
    try:
        return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


def copy_licences(build, licences):
    """The port's own licence (MIT), then the licences of what is built in: the launcher's
    typefaces, aurora, Lua, whatever the build fetched (abseil, libpng, FreeType, zstd, Dear
    ImGui and the rest) and SDL, and Dawn, nod and the shader compiler, which come prebuilt
    without theirs."""
    os.makedirs(licences, exist_ok=True)
    shutil.copy(os.path.join(ROOT, "LICENSE"), os.path.join(licences, "skies-eternal-MIT.txt"))
    shutil.copy(os.path.join(ROOT, "assets", "launcher", "OFL.txt"), os.path.join(licences, "fonts-OFL.txt"))
    shutil.copy(os.path.join(ROOT, "assets", "language", "OFL.txt"),
                os.path.join(licences, "language-letters-OFL.txt"))
    shutil.copy(os.path.join(ROOT, "assets", "font", "font-licenses.txt"),
                os.path.join(licences, "system-font-Apache-2.0.txt"))
    shutil.copy(os.path.join(ROOT, "extern", "aurora", "LICENSE"), os.path.join(licences, "aurora.txt"))
    with open(os.path.join(ROOT, "extern", "lua", "lua.h"), encoding="utf-8", errors="replace") as f:
        lua = f.read()
    start = lua.find("* Copyright (C) 1994")
    if start >= 0:
        end = lua.find("******", start)
        with open(os.path.join(licences, "lua.txt"), "w", encoding="utf-8") as out:
            out.write(lua[start:end if end >= 0 else None])
    for source in sorted(glob.glob(os.path.join(build, "_deps", "*-src")) + glob.glob(os.path.join(build, "_deps", "*-build"))):
        dep = re.sub(r"-(src|build)$", "", os.path.basename(source))
        if dep in ("googletest", "benchmark", "dawn_prebuilt", "nod_prebuilt"):
            continue  # not linked, or below
        dep = dep.replace("_prebuilt", "")
        target = os.path.join(licences, f"{dep}.txt")
        if os.path.exists(target):
            continue
        patterns = ("LICENSE*", "LICENCE*", "COPYING*", "*/LICENSE*", "docs/LICENSE.TXT", "licenses/*/LICENSE*")
        for pattern in patterns:
            found = [p for p in sorted(glob.glob(os.path.join(source, pattern))) if os.path.isfile(p)]
            if found:
                shutil.copy(found[0], target)
                break
    for folder in (os.path.join(ROOT, "platforms", "linux", "licenses"), os.path.join(HERE, "licenses")):
        for licence in sorted(glob.glob(os.path.join(folder, "*.txt"))):
            shutil.copy(licence, licences)


def write_symbols(map_path, out_path):
    """skies-eternal.sym from the linker's map: one "RVA name" line per function, by RVA,
    which the crash report (src/host/crash_report.c) reads to name a stack's frames. Names
    only: the map's object paths stay behind."""
    base = 0x140000000
    code = set()
    rows = {}
    with open(map_path, encoding="utf-8", errors="replace") as f:
        for line in f:
            found = re.match(r"\s*Preferred load address is ([0-9A-Fa-f]+)", line)
            if found:
                base = int(found.group(1), 16)
                continue
            # The section table: " 0001:00000000 0012abcdH .text      CODE"
            found = re.match(r"\s*([0-9A-Fa-f]{4}):[0-9A-Fa-f]{8} [0-9A-Fa-f]{8}H \S+\s+CODE\s*$", line)
            if found:
                code.add(found.group(1).lower())
                continue
            # A symbol: " 0001:00000000       name       0000000140001000 f   object.obj"; link.exe
            # marks functions with f, lld-link leaves it out, so a symbol in a code section counts.
            found = re.match(r"\s*([0-9A-Fa-f]{4}):[0-9A-Fa-f]{8}\s+(\S+)\s+([0-9A-Fa-f]{8,16})(\s+f\b)?", line)
            if found and (found.group(1).lower() in code or found.group(4)):
                rva = int(found.group(3), 16) - base
                if 0 < rva < 1 << 32:
                    rows.setdefault(rva, found.group(2))
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        for rva in sorted(rows):
            f.write(f"{rva:08X} {rows[rva]}\n")
    return len(rows)


def private_patterns():
    """What would name the build machine's user: its home folder and user name, the git
    identity, and SKIES_PRIVATE_PATTERNS (one per line, for names no script should hold)."""
    patterns = os.environ.get("SKIES_PRIVATE_PATTERNS", "").splitlines()
    if os.environ.get("GITHUB_ACTIONS") == "true":
        return sorted({p.strip() for p in patterns if len(p.strip()) >= 4})  # GitHub's runner, nobody's
    home = os.path.expanduser("~")
    if home and home not in ("~", "/", "/root"):
        patterns += [home, home.replace("\\", "/")]
    user = os.environ.get("USERNAME") or os.environ.get("USER")
    if user and user not in ("root", "runner", "runneradmin") and len(user) >= 4:
        patterns.append(user)
    patterns += [git("config", "user.name"), git("config", "user.email")]
    return sorted({p.strip() for p in patterns if p and p.strip() and len(p.strip()) >= 4})


def scan_text(data):
    """A file's bytes as text to search: as they are, and with UTF-16 (the version
    resource, wide strings) read as single bytes."""
    return [data, data.replace(b"\0", b"")]


PORTABLE_TXT = """This is the portable version of Skies Eternal.

While this file is beside skies-eternal.exe, the game keeps your saves, settings and
everything else it writes in the userdata folder here, and nothing in AppData. Delete or
rename this file and the game uses AppData, like the ordinary download.
"""

PORTABLE_README = """This is the portable version
----------------------------
Your saves, settings, mods and logs all stay in this SkiesEternal folder, in userdata,
and nothing goes in AppData. Move or copy the whole folder, to a USB drive or another PC,
and everything comes along. Put your disc in the folder too and it moves with it.

- Keep portable.txt: it is what makes this copy portable.
- Unzip it somewhere you can write to, so not in Program Files.
- To update, unzip the new portable version over this folder. userdata is left alone.
- To bring saves and settings from the ordinary version, copy what is in
  %APPDATA%\\Skies Eternal into userdata (make the folder if it isn't there yet).

"""


def readme_text(version, portable):
    """The player's guide, for either download."""
    with open(os.path.join(HERE, "README.txt"), encoding="utf-8") as f:
        text = f.read()
    words = {
        "@VERSION@": version,
        "@PORTABLE@": PORTABLE_README if portable else "",
        "@HOME@": r"SkiesEternal\userdata" if portable else r"%APPDATA%\Skies Eternal",
        "@HOME_NOTE@": "    (beside skies-eternal.exe)" if portable
                       else r"    (C:\Users\<you>\AppData\Roaming\Skies Eternal)",
        "@HOME_OPEN@": "The game makes it the first time it starts." if portable
                       else "To get there, press Windows + R, type %APPDATA%\\Skies Eternal and press Enter.",
    }
    for mark, word in words.items():
        text = text.replace(mark, word)
    return text


def write_text(path, text):
    """With Windows line endings, for Notepad."""
    with open(path, "w", encoding="utf-8", newline="\r\n") as f:
        f.write(text)


def write_zip(archive_path, stage):
    if os.path.exists(archive_path):
        os.remove(archive_path)
    with zipfile.ZipFile(archive_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for directory, _, files in sorted(os.walk(stage)):
            for file in sorted(files):
                path = os.path.join(directory, file)
                z.write(path, os.path.relpath(path, stage))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("build")
    ap.add_argument("out")
    ap.add_argument("version", nargs="?")
    ap.add_argument("--crt-dir", help="folder holding the Visual C++ runtime DLLs (default: from VCToolsRedistDir)")
    args = ap.parse_args()

    build, out = os.path.abspath(args.build), os.path.abspath(args.out)
    # Release tags are v1.2.3; the public export's tags (public/...) would put a slash in the name.
    version = args.version or git("describe", "--tags", "--match", "v[0-9]*", "--always", "--dirty") or "dev"
    game = os.path.join(build, "skies-eternal.exe")
    importer = os.path.join(build, "dcaudio.exe")
    source = os.path.join(build, "dcaudio-source.tar.gz")
    if not os.path.isfile(game):
        sys.exit(f"package.py: no game at {game}; build the windows-x64-release preset first")
    if not (os.path.isfile(importer) and os.path.isfile(source)):
        sys.exit(f"package.py: no dcaudio.exe or dcaudio-source.tar.gz in {build} (SKIES_WITH_DCAUDIO)")

    name = f"skies-eternal-{version}-windows-x64"
    os.makedirs(out, exist_ok=True)
    stage = tempfile.mkdtemp()
    try:
        folder = os.path.join(stage, "SkiesEternal")
        os.makedirs(folder)
        shutil.copy(game, folder)
        shutil.copy(importer, folder)
        # The starter shader list (decision 0052), beside the game, where aurora looks for it.
        shutil.copy(os.path.join(ROOT, "assets", "starter_pipeline_cache.db"),
                    os.path.join(folder, "initial_pipeline_cache.db"))
        # Function names for the crash report, from the map the link writes beside the game.
        game_map = os.path.join(build, "skies-eternal.map")
        if os.path.isfile(game_map):
            print("Function names for crash reports:", write_symbols(game_map, os.path.join(folder, "skies-eternal.sym")))
        else:
            print(f"package.py: warning: no {game_map}; crash reports will give offsets without names", file=sys.stderr)

        # The DLLs: whatever the game, dcaudio and each DLL taken import, found beside the
        # game in the build (aurora_copy_runtime_dlls put them there) or, for the Visual C++
        # runtime, in Visual Studio's redistributable folder. Dawn opens dxcompiler.dll and
        # dxil.dll itself (LoadLibrary), so they go in by name.
        crt = crt_folder(args.crt_dir)
        wanted = ["dxcompiler.dll", "dxil.dll"]
        queue = [os.path.join(folder, "skies-eternal.exe"), os.path.join(folder, "dcaudio.exe")]
        queue += [os.path.join(build, dll) for dll in wanted if os.path.isfile(os.path.join(build, dll))]
        missing = []
        done = set()
        while queue:
            path = queue.pop(0)
            base = os.path.basename(path).lower()
            if base in done:
                continue
            done.add(base)
            if not path.startswith(folder):
                shutil.copy(path, folder)
                path = os.path.join(folder, os.path.basename(path))
            for dll in pe_imports(path):
                if dll.lower() in done or is_system(dll):
                    continue
                beside = os.path.join(build, dll)
                if os.path.isfile(beside) and not CRT.match(dll):
                    queue.append(beside)
                elif CRT.match(dll) and crt and os.path.isfile(os.path.join(crt, dll)):
                    queue.append(os.path.join(crt, dll))
                else:
                    missing.append(f"{dll} (needed by {os.path.basename(path)})")
        if missing:
            print("package.py: DLLs that are neither in the build nor part of Windows:", file=sys.stderr)
            for line in sorted(set(missing)):
                print(f"  {line}", file=sys.stderr)
            if any(CRT.match(m.split()[0]) for m in missing):
                print("Run from a Visual Studio developer prompt (VCToolsRedistDir), or pass --crt-dir.", file=sys.stderr)
            sys.exit(1)
        shipped = sorted(f for f in os.listdir(folder) if f.lower().endswith((".dll", ".exe")))
        print("Programs and DLLs:", " ".join(shipped))
        for wanted_dll in wanted:
            if wanted_dll not in (s.lower() for s in shipped):
                print(f"package.py: warning: no {wanted_dll} in the build; Dawn's Direct3D 12 backend will not start", file=sys.stderr)

        # The licences, dcaudio's licence and its source, and the README (with Windows line
        # endings, for Notepad).
        licences = os.path.join(folder, "licenses")
        copy_licences(build, licences)
        with tarfile.open(source) as archive:
            member = archive.extractfile("dcaudio-source/COPYING.txt")
            with open(os.path.join(licences, "dcaudio-GPLv3.txt"), "wb") as f:
                f.write(member.read())
        shutil.copy(source, folder)
        print("Licences:", " ".join(sorted(os.listdir(licences))))
        write_text(os.path.join(folder, "README.txt"), readme_text(version, portable=False))
        # What RecompLauncher and Quiver Launcher read to set the game up (docs/launchers.md).
        shutil.copy(os.path.join(ROOT, "recomplauncher.json"), folder)

        # Where and by whom it was built must not show in what ships.
        patterns = [p.encode("utf-8") for p in private_patterns()]
        leaks = []
        for directory, _, files in os.walk(stage):
            for file in files:
                path = os.path.join(directory, file)
                with open(path, "rb") as f:
                    data = f.read()
                texts = scan_text(data.lower())
                for pattern in patterns:
                    if any(pattern.lower() in text for text in texts):
                        leaks.append(os.path.relpath(path, stage))
                        break
        if leaks:
            for leak in leaks:
                print(f"package.py: {leak} holds the build machine's user (a path, name or address)", file=sys.stderr)
            sys.exit("package.py: not packing a download that names its builder")
        with open(os.path.join(folder, "skies-eternal.exe"), "rb") as f:
            exe = f.read()
        print("Build paths in the game (the CI checkout's, from asserts):",
              len(re.findall(rb"[A-Za-z]:\\a\\", exe)), "; other people's (prebuilt libraries):",
              len(re.findall(rb"/Users/|/home/|[A-Za-z]:\\Users\\", exe)))

        archive_path = os.path.join(out, f"{name}.zip")
        write_zip(archive_path, stage)

        # The portable download: the same program, told by portable.txt to keep everything in
        # its own folder (docs/portable.md).
        write_text(os.path.join(folder, "portable.txt"), PORTABLE_TXT)
        write_text(os.path.join(folder, "README.txt"), readme_text(version, portable=True))
        write_zip(os.path.join(out, f"{name}-portable.zip"), stage)

        # The debug information, beside the archives for crash reports.
        pdbs = [p for p in (os.path.join(build, "skies-eternal.pdb"), os.path.join(build, "dcaudio.pdb")) if os.path.isfile(p)]
        if pdbs:
            with zipfile.ZipFile(os.path.join(out, f"{name}-debug-pdb.zip"), "w", zipfile.ZIP_DEFLATED) as z:
                for pdb in pdbs:
                    z.write(pdb, os.path.basename(pdb))
        size = os.path.getsize(archive_path) / (1 << 20)
        print(f"Wrote {archive_path} ({size:.0f} MB) and {name}-portable.zip" + (f" and {name}-debug-pdb.zip" if pdbs else ""))
    finally:
        shutil.rmtree(stage, ignore_errors=True)


if __name__ == "__main__":
    main()
