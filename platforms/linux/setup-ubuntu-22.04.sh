#!/usr/bin/env bash
# Installs what the linux-x64-steamdeck preset needs on Ubuntu 22.04, the system the
# Linux download is built on (docs/steam-deck.md): the Build workflow's Steam Deck job
# runs it on GitHub's ubuntu-22.04 runner, and a Steam Deck runs it in a distrobox
# container to build the game on the Deck itself.
#
# Why 22.04: a program needs a C library at least as new as the one it was built against,
# and 22.04's (2.35) is older than any SteamOS 3 or current desktop Linux. Its own
# compilers are too old for the port, so clang 18 comes from apt.llvm.org and GCC 13's
# C++ library (which the preset links in) from the toolchain PPA, CMake 3.25+ from pip.
set -euo pipefail

sudo=""
[ "$(id -u)" -eq 0 ] || sudo="sudo"
export DEBIAN_FRONTEND=noninteractive

$sudo apt-get update
$sudo apt-get install -y --no-install-recommends ca-certificates gnupg wget lsb-release \
  software-properties-common git python3 python3-pip ninja-build binutils file

# GCC 13's libstdc++ (C++20), which clang uses as the newest GCC it finds.
$sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
# clang 18 and lld.
wget -qO- https://apt.llvm.org/llvm-snapshot.gpg.key | $sudo tee /etc/apt/trusted.gpg.d/apt.llvm.org.asc >/dev/null
echo "deb http://apt.llvm.org/jammy/ llvm-toolchain-jammy-18 main" | $sudo tee /etc/apt/sources.list.d/llvm-18.list >/dev/null
$sudo apt-get update
$sudo apt-get install -y --no-install-recommends g++-13 clang-18 lld-18
$sudo update-alternatives --install /usr/bin/clang clang /usr/bin/clang-18 100
$sudo update-alternatives --install /usr/bin/clang++ clang++ /usr/bin/clang++-18 100
$sudo update-alternatives --install /usr/bin/ld.lld ld.lld /usr/bin/ld.lld-18 100
# --install alone leaves a system that already lists another clang at a higher priority on
# it: GitHub's ubuntu-22.04 runner kept clang 14, which can't compile GCC 13's <chrono>
# (2026-12-10). Select 18 by hand, and stop if something else still answers to clang.
$sudo update-alternatives --set clang /usr/bin/clang-18
$sudo update-alternatives --set clang++ /usr/bin/clang++-18
$sudo update-alternatives --set ld.lld /usr/bin/ld.lld-18
for tool in clang clang++; do
  if ! "$tool" --version | head -1 | grep -q " version 18\."; then
    echo "error: $(command -v "$tool") is $("$tool" --version | head -1), not clang 18" >&2
    exit 1
  fi
done

# The download links aurora's libraries statically from its own copies; package.sh allows
# only the C library and zlib from the system. These headers on the system would make
# aurora take the older system copies (SQLite 3.37 lacks sqlite3_filename) as shared
# libraries: the linux-x64-steamdeck preset stops find_package looking, and a clean 22.04
# (a distrobox, or the release workflow's container) doesn't have them for pkg-config.

# SDL builds from source against these headers and opens the libraries at run time.
$sudo apt-get install -y --no-install-recommends \
  libasound2-dev libpulse-dev libaudio-dev libfribidi-dev libjack-dev libsndio-dev \
  libx11-dev libxext-dev libx11-xcb-dev libxrandr-dev libxcursor-dev libxfixes-dev \
  libxi-dev libxss-dev libxtst-dev libxkbcommon-dev libdrm-dev libgbm-dev \
  libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev \
  libudev-dev libthai-dev libpipewire-0.3-dev libwayland-dev libdecor-0-dev liburing-dev

# Into the system's /usr/local (in a distrobox, the container's own), not the home folder
# a container shares with the Deck.
$sudo python3 -m pip install --upgrade "cmake>=3.25,<4"
# Rust, for the game's own (cmake/SkiesRust.cmake); 22.04's is too old. rustup only fetches it: the
# compiler and cargo are linked to where every user and step finds them.
wget -qO- https://sh.rustup.rs | $sudo env RUSTUP_HOME=/usr/local/rustup CARGO_HOME=/usr/local/cargo \
  sh -s -- -y --quiet --no-modify-path --profile minimal
for tool in cargo rustc; do
  $sudo ln -sf /usr/local/rustup/toolchains/stable-*/bin/"$tool" "/usr/local/bin/$tool"
done
for dev in libsqlite3-dev libpng-dev libfreetype-dev libfreetype6-dev libzstd-dev; do
  if dpkg -s "$dev" >/dev/null 2>&1; then
    echo "warning: $dev is installed; aurora may link the system's copy (use a clean 22.04)" >&2
  fi
done
echo "Ready: $(clang --version | head -1); $(/usr/local/bin/cmake --version | head -1); $(/usr/local/bin/cargo --version)"
