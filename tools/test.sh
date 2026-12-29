#!/bin/bash
# Runs the unit tests, those of the C files first. On Linux they need the wgpu-native that tools/build.sh
# makes, so build first.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
clang -std=c11 -Wall -Wextra -O1 -pthread -o build/c-tests tools/test.c
build/c-tests
if [ "$(uname)" = Linux ]; then export BLOOD_CC=${BLOOD_CC:-$PWD/tools/clang}; fi
exec blood test "$@"
