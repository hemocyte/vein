#!/bin/bash
# Builds Vein into build/vein. Usage: tools/build.sh [other place for the program]
set -euo pipefail
out=$(realpath -m "${1:-$(dirname "$0")/../build/vein}")
cd "$(dirname "$0")/.."
if [ "$(uname)" = Linux ]; then
  # Again after a change to the script or the patch.
  [ "$(cat tools/build-wgpu.sh tools/wgpu-native.patch | sha256sum)" = "$(cat build/wgpu/stamp 2>/dev/null)" ] || tools/build-wgpu.sh
  export BLOOD_CC=$PWD/tools/clang-wgpu
fi
mkdir -p "$(dirname "$out")"
blood build --release vein.main -o "$out"
