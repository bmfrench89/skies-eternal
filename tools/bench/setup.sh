#!/usr/bin/env bash
# A bare Ubuntu 24.04 machine (a cloud session's) made ready for this repository, as root:
#
#   tools/bench/setup.sh            packages, a Python, the submodules, and the Linux build
#   tools/bench/setup.sh blender    and the two Blenders that the model tools' tests want
#   tools/bench/setup.sh android    and what the arm64 library needs: the NDK, FreeType's and SQLite's sources
#
# What is no package goes to $SKIES_TOOLS, by default the folder skies-tools beside the clone. A step that is done is
# passed over, so it can be run again. No key, account or disc is needed (docs/offline-bench.md).
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
tools=${SKIES_TOOLS:-$(dirname "$root")/skies-tools}
mkdir -p "$tools"

base() {
    export DEBIAN_FRONTEND=noninteractive
    # A package source of the image's own that cannot be reached does not matter, as long as the packages come.
    apt-get update -qq || true
    apt-get install -y -qq ninja-build clang lld xvfb xauth mesa-vulkan-drivers vulkan-tools ffmpeg gdb tcl liblua5.4-0 \
        libasound2-dev libpulse-dev libaudio-dev libfribidi-dev libjack-dev libsndio-dev libx11-dev libxext-dev \
        libx11-xcb-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev \
        libdrm-dev libgbm-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev \
        libudev-dev libthai-dev libpipewire-0.3-dev libwayland-dev libdecor-0-dev liburing-dev >/dev/null
    [ -x "$tools/python/bin/pyflakes" ] || {
        python3 -m venv "$tools/python"
        "$tools/python/bin/pip" install -q libclang==18.1.1 numpy pillow pyflakes
    }
    cd "$root"
    GIT_LFS_SKIP_SMUDGE=1 git submodule update --init --depth 1000 extern/aurora
    GIT_LFS_SKIP_SMUDGE=1 git submodule update --init --depth 1 extern/skiesrebuilt-direct extern/lua
    PATH="$tools/python/bin:$PATH" cmake --preset linux-x64-release >"$tools/linux-configure.log" ||
        { tail -20 "$tools/linux-configure.log"; exit 1; }
    cmake --build build/linux-x64-release >"$tools/linux-build.log" 2>&1 ||
        { grep -E "error|FAILED" "$tools/linux-build.log" | head -20; exit 1; }
    echo "built $root/build/linux-x64-release"
}

blender() { # Blender as a Python module, of the oldest and the newest version the tools are held to
    for version in 5.2.2 5.3.1; do
        folder=$tools/blender-$version
        [ -d "$folder/done" ] && continue
        python3 -m venv --clear "$folder"
        "$folder/bin/pip" install -q "bpy==$version" numpy pillow
        mkdir "$folder/done"
    done
    echo "Blender for \$BLENDER and --blender: $tools/blender-5.3.1/bin/python, $tools/blender-5.2.2/bin/python"
}

android() {
    ndk=$tools/ndk/30.0.16248370
    # Google's own download is not among the hosts a cloud session reaches. The NDK is in CircleCI's public image
    # cimg/android as a layer of its own; the digest is checked.
    if [ ! -f "$ndk/source.properties" ]; then
        mkdir -p "$tools/ndk"
        python3 -I - "$tools/ndk/layer.tar.gz" <<'PY'
import hashlib, json, sys, urllib.request as web
REPO, DIGEST = "cimg/android", "sha256:0cc8a96b7bcc532e3903894fdde173f5e55f7863cd6201b219cc5c5d1d945af6"
AGENT = {"User-Agent": "generic-client"}


class NoToken(web.HTTPRedirectHandler):
    """The store the registry sends one to must not be given the registry's token."""
    def redirect_request(self, *args):
        request = super().redirect_request(*args)
        request.remove_header("Authorization")
        return request


ask = f"https://auth.docker.io/token?service=registry.docker.io&scope=repository:{REPO}:pull"
with web.urlopen(web.Request(ask, headers=AGENT), timeout=60) as f:
    token = json.load(f)["token"]
blob = web.Request(f"https://registry-1.docker.io/v2/{REPO}/blobs/{DIGEST}",
                   headers={**AGENT, "Authorization": "Bearer " + token})
sha = hashlib.sha256()
with web.build_opener(NoToken).open(blob, timeout=120) as f, open(sys.argv[1], "wb") as out:
    while data := f.read(1 << 20):
        out.write(data)
        sha.update(data)
if "sha256:" + sha.hexdigest() != DIGEST:
    sys.exit("the NDK's layer is not the one asked for")
PY
        tar -xzf "$tools/ndk/layer.tar.gz" -C "$tools/ndk" --strip-components=4 \
            home/circleci/android-sdk/ndk/30.0.16248370
        rm "$tools/ndk/layer.tar.gz"
    fi
    rustup target add aarch64-linux-android
    # The two sources whose own hosts are not reached either, from their mirrors on GitHub.
    if [ ! -f "$tools/freetype/CMakeLists.txt" ]; then
        mkdir -p "$tools/freetype"
        curl -sSfL --retry 4 https://github.com/freetype/freetype/archive/refs/tags/VER-2-14-3.tar.gz |
            tar -xz -C "$tools/freetype" --strip-components=1
    fi
    if [ ! -f "$tools/sqlite/build/sqlite3.c" ]; then
        mkdir -p "$tools/sqlite/build"
        curl -sSfL --retry 4 https://github.com/sqlite/sqlite/archive/refs/tags/version-3.51.3.tar.gz |
            tar -xz -C "$tools/sqlite" --strip-components=1
        (cd "$tools/sqlite/build" && ../configure >configure.log 2>&1 && make -j4 sqlite3.c >make.log 2>&1)
    fi
    echo "ready for the arm64 library: tools/bench/checks.py --builds"
}

base
for more in "$@"; do
    case $more in
        blender | android) "$more" ;;
        *) echo "what is $more? blender or android" >&2; exit 2 ;;
    esac
done
