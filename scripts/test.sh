#!/bin/bash
# Runs the unit tests, those of the C files first.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
if [ "$(uname)" = Linux ]; then
  (cd packages/vein_host && sha256sum -c --quiet ui_shader.sums) || { echo "Run scripts/build-shader.sh, ui_shader.wgsl and ui_shader.spv don't fit" >&2; exit 1; }
fi
clang -std=c11 -Wall -Wextra -O1 -pthread -o build/c-tests tests/c/vein_host_tests.c
build/c-tests
exec scripts/blood.sh test "$@"
