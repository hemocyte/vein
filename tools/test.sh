#!/bin/bash
# Runs the unit tests, those of the C files first.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
if [ "$(uname)" = Linux ]; then
  (cd libs/vein_host && sha256sum -c --quiet ui_shader.sums) || { echo "Run tools/build-shader.sh, ui_shader.wgsl and ui_shader.spv don't fit" >&2; exit 1; }
fi
clang -std=c11 -Wall -Wextra -O1 -pthread -o build/c-tests tools/test.c
build/c-tests
if [ "$(uname)" = Linux ]; then export BLOOD_CC=${BLOOD_CC:-$PWD/tools/clang}; fi
exec blood test "$@"
