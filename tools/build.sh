#!/bin/bash
# Builds Vein into build/vein. Usage: tools/build.sh [other place for the program]
set -euo pipefail
out=${1:-}
[[ -z $out || $out = /* ]] || out=$PWD/$out   # a Mac has no realpath -m
cd "$(dirname "$0")/.."
out=${out:-$PWD/build/vein}
if [ "$(uname)" = Linux ]; then
  # Again after a change to the script or a patch.
  [ "$(cat tools/build-wgpu.sh tools/wgpu-*.patch | sha256sum)" = "$(cat build/wgpu/stamp 2>/dev/null)" ] || tools/build-wgpu.sh
  export BLOOD_CC=$PWD/tools/clang-wgpu
fi
mkdir -p "$(dirname "$out")"
blood pkg fetch > /dev/null   # needed once on a new computer, 0.1 seconds after that
blood build --release vein.main -o "$out"
