#!/usr/bin/env bash
# Packs a macOS build into the download players open on an Apple silicon Mac
# (docs/macos.md):
#
#   platforms/macos/package.sh <build dir> <out dir> [version]
#
#   cmake --preset macos-app && cmake --build --preset macos-app
#   platforms/macos/package.sh build/macos-app dist
#
# Writes <out dir>/skies-eternal-<version>-macos-arm64.dmg, a disk image holding
# "Skies Eternal.app" (make-app.sh: the game, dcaudio beside it, the icon, signed ad hoc),
# a link to Applications to drag it onto, the player's README, the licences of what is
# built in (also inside the app, so they travel with it) and dcaudio's source archive (it
# is a GPLv3 program of its own). Beside it, skies-eternal-<version>-macos-arm64.zip holds
# the same with no Applications link and recomplauncher.json beside the app, for the game
# launchers that install it (docs/launchers.md). The game's debug information stays beside
# them, as skies-eternal-<version>-macos-arm64-debug.dSYM.zip, for crash reports ("debug" in
# the name keeps game launchers from taking it for the game). Nothing from a disc goes in:
# the player brings the disc (and, if they have it, the console's font).
#
# Stops when the game needs a library a Mac doesn't have (anything outside /usr/lib and
# /System: a Homebrew SDL or abseil, which the macos-app preset builds in instead), when
# it isn't arm64, and when the build machine's user name, home folder, full name or git
# identity shows in what ships, the debug information included.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
build="${1:?usage: package.sh <build dir> <out dir> [version]}"
out="${2:?usage: package.sh <build dir> <out dir> [version]}"
version="${3:-$(git -C "$root" describe --tags --match "v[0-9]*" --always --dirty 2>/dev/null || echo dev)}"

binary="$build/skies-eternal"
[ -x "$binary" ] || { echo "package.sh: no game at $binary; build the macos-app preset first" >&2; exit 1; }
importer="$build/dcaudio"
[ -x "$importer" ] && [ -f "$build/dcaudio-source.tar.gz" ] ||
  { echo "package.sh: no dcaudio or dcaudio-source.tar.gz in $build (SKIES_WITH_DCAUDIO)" >&2; exit 1; }

# Apple silicon only, for now: one architecture, no universal binary.
for program in "$binary" "$importer"; do
  archs="$(lipo -archs "$program")"
  [ "$archs" = arm64 ] || { echo "package.sh: $program is '$archs', not arm64" >&2; exit 1; }
done

# What it links against: the system's libraries and frameworks only. A build that found
# Homebrew's SDL3, abseil, libpng, freetype or zstd links them from /opt/homebrew, which
# a player's Mac doesn't have (and whose builds need the newest macOS).
echo "Libraries it needs:"
otool -L "$binary" | tail -n +2 | sed 's/ (.*//; s/^[[:space:]]*/  /'
for program in "$binary" "$importer"; do
  unexpected="$(otool -L "$program" | tail -n +2 | sed 's/ (.*//; s/^[[:space:]]*//' |
    grep -Ev '^(/usr/lib/|/System/Library/)' || true)"
  if [ -n "$unexpected" ]; then
    echo "package.sh: $(basename "$program") needs libraries a Mac may not have:" >&2
    echo "$unexpected" | sed 's/^/  /' >&2
    echo "Build with the macos-app preset, which builds them in." >&2
    exit 1
  fi
done
if otool -l "$binary" | grep -A2 LC_RPATH | grep -q '/opt/homebrew\|/usr/local'; then
  echo "package.sh: the game keeps a Homebrew run path (LC_RPATH); build with the macos-app preset" >&2
  exit 1
fi

name="skies-eternal-$version-macos-arm64"
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
folder="$stage/Skies Eternal"
mkdir -p "$folder/Licenses" "$out"

"$here/make-app.sh" "$build" "$folder" "$version"
app="$folder/Skies Eternal.app"

# The debug information, beside the image for crash reports (a crash log's UUIDs match
# it), then the shipped copies without it: strip -S drops the debug map, which also
# holds the build folder's paths. It is zipped further down, once the check for the
# builder's name has passed.
rm -rf "$out/$name.dSYM" "$out/$name-debug.dSYM.zip" "$out/$name-dcaudio.dSYM" "$out/$name-dcaudio-debug.dSYM.zip"
debug="$stage/debug"
mkdir "$debug"
dsymutil "$binary" -o "$debug/$name.dSYM"
dsymutil "$importer" -o "$debug/$name-dcaudio.dSYM"
# DWARF names each source by its full path, so by the builder's home folder. The folder's
# own name becomes as many x's: the same length, so every offset in the file still holds,
# and the UUID, which matches it to the app, is untouched.
for home in "$HOME" "/Users/$(id -un)"; do
  find "$debug" -type f -print0 | BUILDER_HOME="$home" LC_ALL=C xargs -0 perl -0777 -i -pe '
    BEGIN { $home = $ENV{BUILDER_HOME}; ($blank = $home) =~ s{([^/]+)$}{"x" x length $1}e }
    s{\Q$home\E(?![\w.-])}{$blank}g'
done
for dsym in "$debug"/*.dSYM; do
  dwarfdump --verify --quiet "$dsym" ||
    { echo "package.sh: $(basename "$dsym") is damaged" >&2; exit 1; }
done
strip -S "$app/Contents/MacOS/skies-eternal" "$app/Contents/MacOS/dcaudio"

# The licences of what is built in: the launcher's typefaces, aurora, Lua, whatever the
# build fetched (SDL, Dear ImGui, abseil, libpng, FreeType, zstd and the rest), and Dawn
# and nod, which come prebuilt without theirs (platforms/linux/licenses).
licenses="$app/Contents/Resources/Licenses"
mkdir -p "$licenses"
cp "$root/assets/launcher/OFL.txt" "$licenses/fonts-OFL.txt"
cp "$root/assets/language/OFL.txt" "$licenses/language-letters-OFL.txt"
cp "$root/assets/font/font-licenses.txt" "$licenses/system-font-Apache-2.0.txt"
cp "$root/extern/aurora/LICENSE" "$licenses/aurora.txt"
sed -n '/^\* Copyright (C) 1994/,/^\*\*\*\*\*\*/p' "$root/extern/lua/lua.h" > "$licenses/lua.txt" || true
for source in "$build"/_deps/*-src "$build"/_deps/*-build; do
  [ -d "$source" ] || continue
  dep="$(basename "$source")"
  dep="${dep%-src}"
  dep="${dep%-build}"
  case "$dep" in googletest | benchmark | *_prebuilt) continue ;; esac # not linked, or below
  for licence in "$source"/LICENSE* "$source"/LICENCE* "$source"/COPYING* "$source"/*/LICENSE* \
                 "$source"/docs/LICENSE.TXT "$source"/LICENSE.txt; do
    [ -f "$licence" ] || continue
    [ -e "$licenses/$dep.txt" ] && continue
    cp "$licence" "$licenses/$dep.txt"
  done
done
cp "$root"/platforms/linux/licenses/*.txt "$licenses/"
# dcaudio is GPLv3 (it links Highly Theoretical): its licence, and its source beside it.
tar -xzOf "$build/dcaudio-source.tar.gz" dcaudio-source/COPYING.txt > "$licenses/dcaudio-GPLv3.txt"
cp "$licenses"/*.txt "$folder/Licenses/"
# The source archive, packed again so it names no owner (tar keeps the user and group
# that wrote each file) and carries no Mac metadata.
mkdir "$stage/source"
tar -xzf "$build/dcaudio-source.tar.gz" -C "$stage/source"
tar -czf "$folder/dcaudio-source.tar.gz" -C "$stage/source" --no-mac-metadata \
  --uid 0 --gid 0 --uname root --gname wheel dcaudio-source
echo "Licences: $(ls "$licenses" | tr '\n' ' ')"

# The bundle changed (stripped, licences added): sign it again.
"$here/sign-app.sh" "$app"

# Where and by whom it was built must not show in what ships. The prebuilt Dawn and nod
# keep their own builders' paths (/Users/<them>/work/dawn, ~/.cargo), which are theirs.
patterns=("$HOME/" "/Users/$(id -un)/")
full_name="$(id -F 2>/dev/null || true)"
[ -n "$full_name" ] && patterns+=("$full_name")
for key in user.name user.email; do
  value="$(git -C "$root" config "$key" 2>/dev/null || true)"
  [ -n "$value" ] && patterns+=("$value")
done
leaks=0
while IFS= read -r -d '' file; do
  leak=0
  for pattern in "${patterns[@]}"; do
    if LC_ALL=C grep -aqiF -- "$pattern" "$file"; then leak=1; fi
  done
  # The debug information is full of paths, so there the user name alone counts too.
  if [[ "$file" == "$debug"/* ]] && LC_ALL=C grep -aqiwF -- "$(id -un)" "$file"; then leak=1; fi
  if [ "$leak" = 1 ]; then
    echo "package.sh: ${file#"$stage"/} holds the build machine's user (a path, name or address)" >&2
    leaks=1
  fi
done < <(find "$folder" "$stage/source" "$debug" -type f -print0)
[ "$leaks" = 0 ] || { echo "package.sh: not packing a download that names its builder" >&2; exit 1; }
echo "Other people's paths in the game (prebuilt Dawn and nod): $(strings -a "$app/Contents/MacOS/skies-eternal" | grep -c '/Users/' || true)"

ditto -c -k --keepParent "$debug/$name.dSYM" "$out/$name-debug.dSYM.zip"
ditto -c -k --keepParent "$debug/$name-dcaudio.dSYM" "$out/$name-dcaudio-debug.dSYM.zip"

# The README, and Applications to drag the app onto.
sed "s/@VERSION@/$version/" "$here/README.txt" > "$folder/README.txt"
ln -s /Applications "$folder/Applications"

rm -f "$out/$name.dmg"
hdiutil create -quiet -volname "Skies Eternal" -srcfolder "$folder" -fs HFS+ -format UDZO \
  -imagekey zlib-level=9 "$out/$name.dmg"

# The zip game launchers install (docs/launchers.md): the app at the top with
# recomplauncher.json beside it, and the rest of the image but its Applications link.
rm "$folder/Applications"
cp "$root/recomplauncher.json" "$folder/"
rm -f "$out/$name.zip"
ditto -c -k --norsrc "$folder" "$out/$name.zip"
echo "Wrote $out/$name.dmg ($(du -h "$out/$name.dmg" | awk '{print $1}')), $out/$name.zip" \
  "($(du -h "$out/$name.zip" | awk '{print $1}')) and $out/$name-debug.dSYM.zip"
