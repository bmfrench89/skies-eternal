#!/bin/sh
# Differential test of src/host/dsp.c against a base revision (default: main).
#   tools/perf/dsp_diff.sh [base] [scenarios]
# Needs a C compiler and aurora's headers (git submodule update --init); SDL is not used.
set -e
base=${1:-main}
scenarios=${2:-40000}
root=$(git rev-parse --show-toplevel)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git -C "$root" show "$base:src/host/dsp.c" > "$work/dsp_old.c"
cp "$root/src/host/dsp.c" "$work/dsp_new.c"
inc="-I $root/extern/aurora/include -I $root/src/host -I $root/src -DTARGET_PC"
cc=${CC:-cc}
$cc -O2 -c $inc -Dskies_dsp_run=skies_dsp_run_old "$work/dsp_old.c" -o "$work/old.o"
$cc -O2 -c $inc -Dskies_dsp_run=skies_dsp_run_new "$work/dsp_new.c" -o "$work/new.o"
$cc -O2 "$root/tools/perf/dsp_diff.c" "$work/old.o" "$work/new.o" -lm -o "$work/dsp_diff"
"$work/dsp_diff" "$scenarios"
