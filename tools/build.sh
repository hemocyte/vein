#!/bin/bash
# Builds Vein into build/vein. Usage: tools/build.sh [other place for the program]
set -euo pipefail
out=${1:-}
[[ -z $out || $out = /* ]] || out=$PWD/$out   # a Mac has no realpath -m
cd "$(dirname "$0")/.."
out=${out:-$PWD/build/vein}
if [ "$(uname)" = Linux ]; then export BLOOD_CC=${BLOOD_CC:-$PWD/tools/clang}; fi
mkdir -p "$(dirname "$out")"
blood pkg fetch > /dev/null   # needed once on a new computer, 0.1 seconds after that
blood build --release vein.main -o "$out"
