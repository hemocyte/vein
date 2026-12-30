#!/bin/bash
# Unpacks sway and the tools that the benchmark and the window tests need into ~/.cache/vein-tools/sway, or
# $VEIN_TOOLS/sway. All checkouts share that folder. Installs nothing.
# Usage: scripts/setup.sh | scripts/setup.sh --gnome (GNOME's window manager instead, for tests/window/gnome.py)
set -euo pipefail
case ${1:-} in
  --gnome) exec "$(dirname "$0")/lib/get-mutter.sh" ;;
  "") ;;
  *) echo "Usage: scripts/setup.sh [--gnome]" >&2; exit 2 ;;
esac
T=${VEIN_TOOLS:-$HOME/.cache/vein-tools}
mkdir -p "$T/sway"
D=$(mktemp -d "$T/debs.XXX"); trap 'rm -rf "$D"' EXIT
cd "$D"
apt-get download sway grim libwlroots-0.19 libliftoff0 libxcb-errors0 libxcb-ewmh2 \
  libxcb-icccm4 libxcb-render-util0 libxcb-res0 libxcb-xinput0 fonts-jetbrains-mono fonts-dejavu-mono fonts-ubuntu
for f in *.deb; do dpkg -x "$f" "$T/sway"; done
missing=$(LD_LIBRARY_PATH=$T/sway/usr/lib/x86_64-linux-gnu ldd "$T"/sway/usr/bin/{sway,swaymsg,grim} | grep 'not found' | sort -u || true)
if [ -n "$missing" ]; then echo "These libraries are missing too:"; echo "$missing"; exit 1; fi
echo "Ready in $T/sway"
