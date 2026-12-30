#!/bin/bash
# Builds the virtual keyboard and mouse into build/window.
set -euo pipefail
cd "$(dirname "$0")/../../tests/window"; out=../../build/window; mkdir -p $out
gen() { wayland-scanner client-header "$1" "$out/$2.h"; wayland-scanner private-code "$1" "$out/$2.c"; }
gen virtual-pointer.xml virtual-pointer
gen ../../bench/virtual-keyboard-unstable-v1.xml virtual-keyboard
clang -O2 -Wall -Wextra -I$out drive.c $out/virtual-pointer.c $out/virtual-keyboard.c -lwayland-client -lxkbcommon -o $out/drive
clang -O2 -Wall -Wextra -shared -fPIC wrong-driver.c -o $out/wrong-driver.so
