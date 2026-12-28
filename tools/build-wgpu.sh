#!/bin/bash
# Builds Vein's own version of wgpu-native, the graphics library that `ui` uses on Linux, into
# build/wgpu. Needs git, Clang and Rust from rustup.rs. Takes about two minutes. tools/build.sh runs
# it when needed.
#
# It differs from the official build in three ways:
# - It reserves 12 MB of graphics memory at start instead of 192 (wgpu-native.patch).
# - It has only Vulkan and WGSL, the two things `ui` uses. OpenGL, SPIR-V and GLSL are left out.
# - It is a static library, so it ends up inside Vein and there is no extra file to install.
set -euo pipefail
VERSION=v29.0.1.1
# The commit of that version. Git checks that the source it gets matches this.
COMMIT=6aed50955d934ac36049ba8d002034841633ae02
cd "$(dirname "$0")/.."
patch=$PWD/tools/wgpu-native.patch; out=$PWD/build/wgpu; src=$out/src
command -v cargo > /dev/null || { echo "Rust is missing. Get it from https://rustup.rs" >&2; exit 1; }

mkdir -p "$src" "$out/lib"
rm -f "$out/stamp"
git -C "$src" init -q
git -C "$src" fetch -q --depth 1 https://github.com/gfx-rs/wgpu-native "$COMMIT"
git -C "$src" checkout -q -f "$COMMIT"
git -C "$src" submodule -q update --init --depth 1 ffi/webgpu-headers
git -C "$src" apply "$patch"
# `ui` is compiled with the installed headers, and they have to fit the library.
for h in ffi/webgpu-headers/webgpu.h ffi/wgpu.h; do
  cmp -s "$src/$h" "/usr/local/include/webgpu/${h##*/}" || { echo "Run sudo tools/install-wgpu-headers.sh first" >&2; exit 1; }
done
echo "Building wgpu-native $VERSION"
# The parts that are left out cause warnings about unused code.
(cd "$src" && RUSTFLAGS=-Awarnings CARGO_PROFILE_RELEASE_LTO=fat CARGO_PROFILE_RELEASE_CODEGEN_UNITS=1 CARGO_PROFILE_RELEASE_PANIC=abort \
  cargo rustc -q --release --locked --lib --crate-type staticlib --no-default-features --features wgsl,vulkan)
cp "$src/target/release/libwgpu_native.a" "$out/lib/"
cat tools/build-wgpu.sh "$patch" | sha256sum > "$out/stamp"
