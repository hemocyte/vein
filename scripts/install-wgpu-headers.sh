#!/bin/bash
# Puts the two header files of wgpu-native 29.0.1.1 where Blood lets `ui` read them: it refuses
# headers from Vein's own folder. Usage: sudo scripts/install-wgpu-headers.sh [FOLDER]
# Blood: hemocyte/.github#30.
set -euo pipefail
to=${1:-/usr/local/include/webgpu}
tmp=$(mktemp -d /var/tmp/wgpu.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
get() { curl -sSfL -m 60 -o "$tmp/$1" "https://raw.githubusercontent.com/$2/$1"; echo "$3  $tmp/$1" | sha256sum -c -; }
get wgpu.h gfx-rs/wgpu-native/6aed50955d934ac36049ba8d002034841633ae02/ffi 7bd23656d394f620a804b1f174444ea17082b6d330a2fca0c0e6b1121ec4b284
get webgpu.h webgpu-native/webgpu-headers/673658bc2bd70ec39fc55ebe6bb0173cf6d0a603 a483031c3fed05ea5dd1c74082a71676c46c5b2b820ccca10da515c033efc997
install -d "$to"
install -m 644 "$tmp/wgpu.h" "$tmp/webgpu.h" "$to/"
