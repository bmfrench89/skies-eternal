#!/usr/bin/env bash
# Builds the macOS downloads on this Mac and adds them to a version's draft release, which
# the Release workflow made from the version tag without them (the workflow builds no
# macOS: GitHub's hosted Macs were rarely free when a run asked for one; Endymion,
# 2026-12-15):
#
#   platforms/macos/release-upload.sh <version> [owner/repo]
#
#   git checkout v1.3.0
#   GH_TOKEN=$(gh auth token --user <the releasing account>) platforms/macos/release-upload.sh 1.3.0
#
# Run it in a clone of the repository the release is on, checked out at the version's tag
# (v<version>), so the Mac's downloads are built from the same sources as the others. It
# builds the macos-app preset with SKIES_VERSION set to the version, packs it with
# package.sh into dist-macos/, uploads the disk image, the zip for the game launchers and
# the two debug zips to the draft (replacing any the draft has), replaces their lines in
# SHA256SUMS.txt, and drops "The macOS download is still to come." from the notes.
# It touches only a draft: once a release is published it stops.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
version="${1:?usage: release-upload.sh <version> [owner/repo]}"
version="${version#v}"
tag="v$version"
cd "$root"
repo="${2:-$(gh repo view --json nameWithOwner --jq .nameWithOwner)}"

[ "$(uname -s)" = Darwin ] || { echo "release-upload.sh: run it on the Mac" >&2; exit 1; }
[ -z "$(git status --porcelain --untracked-files=no)" ] ||
  { echo "release-upload.sh: the checkout has changes; build the tag as it is" >&2; exit 1; }
git rev-parse -q --verify "refs/tags/$tag" >/dev/null ||
  { echo "release-upload.sh: no tag $tag here (git fetch --tags)" >&2; exit 1; }
[ "$(git rev-parse HEAD)" = "$(git rev-parse "$tag^{commit}")" ] ||
  { echo "release-upload.sh: HEAD is not $tag (git checkout $tag)" >&2; exit 1; }

draft="$(gh release view "$tag" --repo "$repo" --json isDraft --jq .isDraft 2>/dev/null)" ||
  { echo "release-upload.sh: $repo has no release $tag yet; wait for the Release workflow's draft" >&2; exit 1; }
[ "$draft" = true ] ||
  { echo "release-upload.sh: $repo's $tag is published; it changes only while it is a draft" >&2; exit 1; }

echo "== Building $tag for macOS from $(git rev-parse --short HEAD)"
# Configuring again makes CMake read this version (cmake/SkiesVersion.cmake).
SKIES_VERSION="$version" cmake --preset macos-app
cmake --build --preset macos-app

out="$root/dist-macos"
rm -rf "$out"
platforms/macos/package.sh build/macos-app "$out" "$version"
files=("$out"/*.dmg "$out"/*.zip)
for file in "${files[@]}"; do
  case "$(basename "$file")" in
    skies-eternal-"$version"-macos-*) ;;
    *) echo "release-upload.sh: unexpected file $file" >&2; exit 1 ;;
  esac
done

echo "== Sums"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
gh release download "$tag" --repo "$repo" --pattern SHA256SUMS.txt --dir "$work"
grep -v -- '-macos-' "$work/SHA256SUMS.txt" > "$work/sums.new" || true
(cd "$out" && shasum -a 256 -- *.dmg *.zip) >> "$work/sums.new"
sort -k2 "$work/sums.new" > "$work/SHA256SUMS.txt"
cat "$work/SHA256SUMS.txt"

echo "== Uploading to $repo $tag (draft)"
gh release upload "$tag" "${files[@]}" "$work/SHA256SUMS.txt" --repo "$repo" --clobber

body="$(gh release view "$tag" --repo "$repo" --json body --jq .body)"
sentence=" The macOS download is still to come."
if [[ "$body" == *"$sentence"* ]]; then
  body="${body/"$sentence"/}"
  gh release edit "$tag" --repo "$repo" --notes "$body"
  echo "Dropped \"${sentence# }\" from the notes."
fi
echo "Done: $(printf '%s\n' "${files[@]}" | xargs -n1 basename | tr '\n' ' ')"
