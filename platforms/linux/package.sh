#!/usr/bin/env bash
# Packs a Linux build into the download players unpack on a Steam Deck or a Linux PC
# (docs/steam-deck.md):
#
#   platforms/linux/package.sh <build dir> <out dir> [version]
#
#   cmake --preset linux-x64-steamdeck && cmake --build --preset linux-x64-steamdeck
#   platforms/linux/package.sh build/linux-x64-steamdeck dist
#
# Writes <out dir>/skies-eternal-<version>-linux-x86_64.tar.gz, holding one folder,
# SkiesEternal/: the game (its debug information split off beside the archive, as
# skies-eternal-<version>-linux-x86_64.debug), the desktop entry and its icons, the script
# that adds it to the applications menu (where Steam's "Add a Non-Steam Game" lists it),
# the player's README, recomplauncher.json (which game launchers read: docs/launchers.md),
# the licences of what is built in, and dcaudio, the Dreamcast music
# importer the launcher runs (a GPLv3 program of its own, with its source archive). Nothing
# from a disc goes in:
# the player brings the disc (and, if they have it, the console's font).
#
# Stops when the game needs a shared library a Steam Deck may not have (anything past the
# C library, zlib and the libraries SDL and Dawn open as they start), and says how new a C
# library it needs.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
build="${1:?usage: package.sh <build dir> <out dir> [version]}"
out="${2:?usage: package.sh <build dir> <out dir> [version]}"
version="${3:-$(git -C "$root" describe --tags --match "v[0-9]*" --always --dirty 2>/dev/null || echo dev)}"

binary="$build/skies-eternal"
[ -x "$binary" ] || { echo "package.sh: no game at $binary; build the linux-x64-steamdeck preset first" >&2; exit 1; }
importer="$build/dcaudio"
[ -x "$importer" ] && [ -f "$build/dcaudio-source.tar.gz" ] ||
  { echo "package.sh: no dcaudio or dcaudio-source.tar.gz in $build (SKIES_WITH_DCAUDIO)" >&2; exit 1; }

name="skies-eternal-$version-linux-x86_64"
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
folder="$stage/SkiesEternal"
mkdir -p "$folder/icons" "$folder/licenses" "$out"

# The game, without its debug information, which stays beside the archive for crash reports.
cp "$binary" "$folder/skies-eternal"
objcopy --only-keep-debug "$binary" "$out/$name.debug"
strip --strip-debug --strip-unneeded "$folder/skies-eternal"
objcopy --add-gnu-debuglink="$out/$name.debug" "$folder/skies-eternal"

# What it links against. libstdc++ and libgcc are linked in (SKIES_STATIC_CXX_RUNTIME);
# SDL opens the display, sound and controller libraries itself, and Dawn opens Vulkan.
# zlib too: libpng's build finds the system's, and every Linux has it (SteamOS in /usr/lib).
allowed='^(libc|libm|libdl|libpthread|librt|libresolv|libutil|libz|ld-linux-x86-64)\.so'
needed="$(readelf -d "$folder/skies-eternal" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p')"
echo "Shared libraries it needs:"
echo "$needed" | sed 's/^/  /'
unexpected="$(echo "$needed" | grep -Ev "$allowed" || true)"
if [ -n "$unexpected" ]; then
  echo "package.sh: the game needs libraries a Steam Deck may not have:" >&2
  echo "$unexpected" | sed 's/^/  /' >&2
  echo "Build with the linux-x64-steamdeck preset (static C++ runtime), or bundle them." >&2
  exit 1
fi
# The Dreamcast music importer, beside the game where the launcher looks for it, held to
# the same libraries.
cp "$importer" "$folder/dcaudio"
strip --strip-unneeded "$folder/dcaudio"
unexpected="$(readelf -d "$folder/dcaudio" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | grep -Ev "$allowed" || true)"
if [ -n "$unexpected" ]; then
  echo "package.sh: dcaudio needs libraries a Steam Deck may not have:" >&2
  echo "$unexpected" | sed 's/^/  /' >&2
  exit 1
fi
glibc="$(objdump -T "$folder/skies-eternal" "$folder/dcaudio" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1)"
echo "Newest C library symbol it needs: $glibc"

# Where the build ran must not show in what ships (a home folder in a path the binary
# keeps, an assert's file name, say).
if strings "$folder/skies-eternal" | grep -E '/Users/[^/]+/' | head -5 | grep -q .; then
  echo "package.sh: warning: the game holds macOS home-folder paths:" >&2
  strings "$folder/skies-eternal" | grep -E '/Users/[^/]+/' | head -5 >&2
fi

# The starter shader list (decision 0052), beside the game, where aurora looks for it.
cp "$root/assets/starter_pipeline_cache.db" "$folder/initial_pipeline_cache.db"

# The desktop entry, its icons, the menu script and the README.
cp "$here/skies-eternal.desktop" "$here/install-desktop-entry.sh" "$folder/"
chmod +x "$folder/install-desktop-entry.sh"
cp "$here"/icons/skies-eternal-*.png "$folder/icons/"
sed "s/@VERSION@/$version/" "$here/README.txt" > "$folder/README.txt"
# What RecompLauncher and Quiver Launcher read to set the game up (docs/launchers.md).
cp "$root/recomplauncher.json" "$folder/"

# The licences of what is built in: the launcher's typefaces, aurora, Lua, whatever the
# build fetched (SDL, Dear ImGui and their own dependencies), and Dawn and nod.
cp "$root/assets/launcher/OFL.txt" "$folder/licenses/fonts-OFL.txt"
cp "$root/assets/language/OFL.txt" "$folder/licenses/language-letters-OFL.txt"
cp "$root/assets/font/font-licenses.txt" "$folder/licenses/system-font-Apache-2.0.txt"
cp "$root/extern/aurora/LICENSE" "$folder/licenses/aurora.txt"
sed -n '/^\* Copyright (C) 1994/,/^\*\*\*\*\*\*/p' "$root/extern/lua/lua.h" > "$folder/licenses/lua.txt" || true
for source in "$build"/_deps/*-src "$build"/_deps/*-build; do
  [ -d "$source" ] || continue
  dep="$(basename "$source")"
  dep="${dep%-src}"
  dep="${dep%-build}"
  case "$dep" in googletest | benchmark) continue ;; esac # fetched, not linked
  for licence in "$source"/LICENSE* "$source"/LICENCE* "$source"/COPYING* "$source"/*/LICENSE*; do
    [ -f "$licence" ] || continue
    [ -e "$folder/licenses/$dep.txt" ] && continue
    cp "$licence" "$folder/licenses/$dep.txt"
  done
done
# Dawn and nod come prebuilt without their licences: platforms/linux/licenses has them.
cp "$here"/licenses/*.txt "$folder/licenses/"
# dcaudio is GPLv3 (it links Highly Theoretical): its licence, and its source beside it.
# The loop above copied the fetched sources' licences as dcaudio_ht.txt and dcaudio_chdr.txt.
tar -xzOf "$build/dcaudio-source.tar.gz" dcaudio-source/COPYING.txt > "$folder/licenses/dcaudio-GPLv3.txt"
cp "$build/dcaudio-source.tar.gz" "$folder/"
echo "Licences: $(ls "$folder/licenses" | tr '\n' ' ')"

tar -C "$stage" -czf "$out/$name.tar.gz" SkiesEternal
echo "Wrote $out/$name.tar.gz ($(du -h "$out/$name.tar.gz" | cut -f1)) and $out/$name.debug"
