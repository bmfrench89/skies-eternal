#!/usr/bin/env bash
# Puts a macOS build together as an app, "Skies Eternal.app" (docs/macos.md):
#
#   platforms/macos/make-app.sh <build dir> <out dir> [version]
#
# The bundle holds the game as Contents/MacOS/skies-eternal (what a double-click starts:
# with no --disc it opens the launcher), dcaudio beside it (dc_import.cpp looks in
# ../MacOS from SDL's base path, which in an app is Contents/Resources), the Info.plist
# filled in from Info.plist.in, and AppIcon.icns. It is signed ad hoc: no Developer ID,
# so no name in the signature, and the player opens it the first time as README.txt says.
#
# The build target `app` (cmake --build --preset macos-app --target app) runs this on the
# build directory itself; package.sh runs it on a staging folder and strips and signs the
# result again for the download.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
build="${1:?usage: make-app.sh <build dir> <out dir> [version]}"
out="${2:?usage: make-app.sh <build dir> <out dir> [version]}"
version="${3:-$(git -C "$root" describe --tags --match "v[0-9]*" --always --dirty 2>/dev/null || echo dev)}"

binary="$build/skies-eternal"
[ -x "$binary" ] || { echo "make-app.sh: no game at $binary" >&2; exit 1; }

# CFBundleShortVersionString takes up to three numbers: a tag's (v1.2.3 -> 1.2.3), else
# 0.0.0 for an untagged build, whose whole version (a commit) is in SkiesEternalVersion.
# The number must end the tag or come before git describe's -<n>-g<commit>, so a commit
# hash that starts with digits (2325e1e3) is not taken for one.
short="$(echo "$version" | sed -nE 's/^v?([0-9]+(\.[0-9]+){0,2})(-.*)?$/\1/p')"
short="${short:-0.0.0}"
# CFBundleVersion: the commit count, which only grows.
number="$(git -C "$root" rev-list --count HEAD 2>/dev/null || echo 1)"
# LSMinimumSystemVersion: what the game was linked for (CMAKE_OSX_DEPLOYMENT_TARGET),
# from its load command, so the two never disagree.
minimum="$(otool -l "$binary" | awk '/LC_BUILD_VERSION/ { found = 1 } found && $1 == "minos" { print $2; exit }')"
[ -n "$minimum" ] || { echo "make-app.sh: no LC_BUILD_VERSION in $binary" >&2; exit 1; }

app="$out/Skies Eternal.app"
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
sed -e "s/@SHORT_VERSION@/$short/" -e "s/@BUILD_NUMBER@/$number/" -e "s/@VERSION@/$version/" \
    -e "s/@MINIMUM_SYSTEM@/$minimum/" "$here/Info.plist.in" > "$app/Contents/Info.plist"
plutil -lint "$app/Contents/Info.plist" > /dev/null
printf 'APPL????' > "$app/Contents/PkgInfo"
cp "$here/AppIcon.icns" "$app/Contents/Resources/AppIcon.icns"
cp "$binary" "$app/Contents/MacOS/skies-eternal"
# The starter shader list (decision 0052), where SDL's base path is in an app.
cp "$root/assets/starter_pipeline_cache.db" "$app/Contents/Resources/initial_pipeline_cache.db"
if [ -x "$build/dcaudio" ]; then
  cp "$build/dcaudio" "$app/Contents/MacOS/dcaudio"
else
  echo "make-app.sh: no dcaudio in $build; the launcher's Dreamcast music import will be off" >&2
fi

"$here/sign-app.sh" "$app"
echo "Wrote $app ($version, macOS $minimum or later)"
