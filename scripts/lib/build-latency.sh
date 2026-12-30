#!/bin/bash
# Builds the latency tool into build/bench.
set -euo pipefail
cd "$(dirname "$0")/../../bench"; out=../build/bench; mkdir -p $out
gen() { wayland-scanner client-header "$1" "$out/$2.h"; wayland-scanner private-code "$1" "$out/$2.c"; }
gen wlr-screencopy-unstable-v1.xml screencopy
gen virtual-keyboard-unstable-v1.xml virtual-keyboard
clang -O2 -Wall -Wextra -I$out latency.c $out/screencopy.c $out/virtual-keyboard.c -lwayland-client -lxkbcommon -o $out/latency
