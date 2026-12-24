#!/bin/zsh
# The parity survey over a list of starts, one run at a time: port, Dolphin, compare. Stops
# when the disk has under 60 GB free. PARITY_BUILD names the port's build
# (default macos-release).
cd "${0:A:h}/../.." || exit 1
for s in "$@"; do
  free=$(df -g "$HOME" | awk 'NR==2 {print $4}')
  if (( free < 60 )); then echo "STOPPED: $free GB free"; exit 1; fi
  python3 tools/parity/parity.py port $s --build ${PARITY_BUILD:-macos-release} && python3 tools/parity/parity.py dolphin $s \
    && python3 tools/parity/parity.py compare $s || echo "FAILED $s"
done
echo "TOUR-DONE"
