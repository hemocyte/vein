#!/bin/bash
# Installs wgpu-native v29 in /usr/local, where Blood looks for it. Usage: sudo tools/install-wgpu.sh
set -euo pipefail
VERSION=v29.0.1.1
SHA256=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
[ "$(uname -m)" = x86_64 ] || { echo "This script only knows the x86-64 build." >&2; exit 1; }
tmp=$(mktemp -d /var/tmp/wgpu.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
curl -sfL -m 90 -o "$tmp/w.zip" "https://github.com/gfx-rs/wgpu-native/releases/download/$VERSION/wgpu-linux-x86_64-release.zip"
echo "$SHA256  $tmp/w.zip" | sha256sum -c -
unzip -q "$tmp/w.zip" -d "$tmp/w"
install -d /usr/local/include/webgpu
install -m 644 "$tmp"/w/include/webgpu/*.h /usr/local/include/webgpu/
install -m 755 "$tmp/w/lib/libwgpu_native.so" /usr/local/lib/
ldconfig
