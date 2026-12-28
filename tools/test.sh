#!/bin/bash
# Runs the unit tests. On Linux they need the wgpu-native that tools/build.sh makes, so build first.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ "$(uname)" = Linux ]; then export BLOOD_CC=$PWD/tools/clang-wgpu; fi
exec blood test "$@"
