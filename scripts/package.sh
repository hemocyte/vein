#!/bin/bash
# Packs build/vein for a release into dist/, with what it takes to install it: scripts/install.sh, the menu
# entry and the icon. Usage: scripts/package.sh
set -euo pipefail
cd "$(dirname "$0")/.."
. scripts/toolchain.sh   # sets BLOOD and BLOOD_SYSTEM
[ "$BLOOD_SYSTEM" = linux-x86_64 ] || { echo "There are only releases for Linux on x86-64" >&2; exit 1; }
said=$(build/vein --version)
name=vein-${said##* }-linux-x64
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/$name"/{licenses/blood,scripts} dist
cp build/vein LICENSE README.md "$work/$name"
cp -R packaging "$work/$name"
cp scripts/install.sh "$work/$name/scripts"
cp THIRD-PARTY-NOTICES.md "$work/$name/licenses"
# Vein contains parts of Blood, so these come from the version that built it.
cp "$(dirname "$BLOOD")"/{LICENSE,THIRD-PARTY-NOTICES.md,UNICODE-LICENSE.txt} "$work/$name/licenses/blood"
tar -czf "dist/$name.tar.gz" -C "$work" "$name"
echo "dist/$name.tar.gz"
