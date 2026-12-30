#!/bin/bash
# Builds Vein into build/vein. Usage: scripts/build.sh [other place for the program]
set -euo pipefail
out=${1:-}
[[ -z $out || $out = /* ]] || out=$PWD/$out   # a Mac has no realpath -m
cd "$(dirname "$0")/.."
out=${out:-$PWD/build/vein}
mkdir -p "$(dirname "$out")"
scripts/blood.sh pkg fetch > /dev/null   # needed once on a new computer, 0.1 seconds after that
scripts/blood.sh build --release vein.main -o "$out"
