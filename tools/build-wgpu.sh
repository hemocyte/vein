#!/bin/bash
# Builds Vein's own version of wgpu-native, the graphics library that `ui` uses on Linux, into
# build/wgpu. Needs git, curl, Clang and Rust from rustup.rs. Takes about two minutes, and
# tools/build.sh runs it when needed.
#
# It differs from the official build in these ways. wgpu-native.patch has the first two, and every
# other wgpu-*.patch has one change of its own, described at its top. They go on in the order of their
# names, and each can be left out, unless the top of another says that it needs it. To change one, commit
# the source with the others, and diff.
# - `veinSetChangedRows` tells the graphics driver which rows changed, so that the desktop redraws
#   only those.
# - It reserves little graphics memory at start instead of 192 MB.
# - It has only Vulkan and WGSL, the two things `ui` uses. OpenGL, SPIR-V and GLSL are left out.
# - It is a static library, so it ends up inside Vein and there is no extra file to install.
set -euo pipefail
VERSION=v29.0.1.1
# The commit of that version. Git checks that the source it gets matches this.
COMMIT=6aed50955d934ac36049ba8d002034841633ae02
cd "$(dirname "$0")/.."
# The parts of wgpu that patches change: wgpu-hal talks to the driver, and gpu-allocator hands out
# graphics memory. Cargo.lock of that version has these checksums.
CRATES="wgpu-hal 29.0.3 31f8e1a9e7a8512f276f7c62e018c7fa8d60954303fed2e5750114332049193f
gpu-allocator 0.28.0 51255ea7cfaadb6c5f1528d43e92a82acb2b96c43365989a28b2d44ee38f8795"
out=$PWD/build/wgpu; src=$out/src
command -v cargo > /dev/null || { echo "Rust is missing. Get it from https://rustup.rs" >&2; exit 1; }

mkdir -p "$src" "$out/lib"
rm -f "$out/stamp"
git -C "$src" init -q
git -C "$src" fetch -q --depth 1 https://github.com/gfx-rs/wgpu-native "$COMMIT"
git -C "$src" checkout -q -f "$COMMIT"
# Files that a patch added the last time.
git -C "$src" clean -qfd src
git -C "$src" submodule -q update --init --depth 1 ffi/webgpu-headers
while read -r name version sum; do
  curl -sSfL -m 60 -o "$out/$name.crate" "https://static.crates.io/crates/$name/$name-$version.crate"
  echo "$sum  $out/$name.crate" | sha256sum -c --quiet -
  rm -rf "${src:?}/$name" "$src/$name-$version"
  tar -xzf "$out/$name.crate" -C "$src"
  mv "$src/$name-$version" "$src/$name"
done <<< "$CRATES"
for patch in tools/wgpu-*.patch; do git -C "$src" apply "$PWD/$patch"; done
# `ui` is compiled with the installed headers, and they have to fit the library.
for h in ffi/webgpu-headers/webgpu.h ffi/wgpu.h; do
  cmp -s "$src/$h" "/usr/local/include/webgpu/${h##*/}" || { echo "Run sudo tools/install-wgpu-headers.sh first" >&2; exit 1; }
done
echo "Building wgpu-native $VERSION"
# The parts that are left out cause warnings about unused code.
(cd "$src" && RUSTFLAGS=-Awarnings CARGO_PROFILE_RELEASE_LTO=fat CARGO_PROFILE_RELEASE_CODEGEN_UNITS=1 CARGO_PROFILE_RELEASE_PANIC=abort \
  cargo rustc -q --release --locked --lib --crate-type staticlib --no-default-features --features wgsl,vulkan)
cp "$src/target/release/libwgpu_native.a" "$out/lib/"
cat tools/build-wgpu.sh tools/wgpu-*.patch | sha256sum > "$out/stamp"
