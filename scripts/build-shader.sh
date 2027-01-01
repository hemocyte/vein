#!/bin/bash
# Compiles ui_shader.wgsl into ui_shader.spv, which Vein gives to the graphics driver. Only needed when
# the shader in `ui` changed: with a new Blood version, copy linux/shaders.wgsl.inc from its `ui` package
# to ui_shader.wgsl first. It needs naga, the compiler that wgpu uses, and that needs Rust:
#   cargo install naga-cli --version 29.0.3 --locked
# A program in NAGA is used instead of the installed one.
set -euo pipefail
cd "$(dirname "$0")/../packages/vein_host"
naga=${NAGA:-naga}
[ "$("$naga" --version)" = 29.0.3 ] || { echo "Get naga 29.0.3 first, see the top of scripts/build-shader.sh" >&2; exit 1; }
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT

# `ui` thinks that its texture of glyphs has 2048 rows, and vulkan_draw.c starts with 256. So the shader
# has to ask how many there are.
python3 - ui_shader.wgsl "$work/ui.wgsl" <<'P'
import sys
text = open(sys.argv[1]).read()
first = '    let cov = sample_glyph_tex(atlas, atlas_samp, in).r;\n'
# The texture of the emoji always has all its rows, and shares this function.
shared = 'let texel = 1.0 / vec2<f32>(textureDimensions(tex));'
if text.count(first) != 1 or text.count('atlas_samp') != 2 or text.count(shared) != 1 or text.count('(atlas)') != 0:
    sys.exit('ui_shader.wgsl reads the glyphs in a new way, so scripts/build-shader.sh has to change too')
rows = '''    var glyph = in;
    glyph.uv.y *= 2048.0 / f32(textureDimensions(atlas).y);
'''
open(sys.argv[2], 'w').write(text.replace(first, rows + first.replace(', in)', ', glyph)')))
P
"$naga" "$work/ui.wgsl" "$work/ui.spv" --spirv-version 1.3 --keep-coordinate-space
cp "$work/ui.spv" ui_shader.spv
# scripts/test.sh sees with this when only one of the two files changed.
sha256sum ui_shader.wgsl ui_shader.spv > ui_shader.sums
