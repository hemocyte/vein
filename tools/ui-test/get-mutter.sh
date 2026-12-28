#!/bin/bash
# Unpacks GNOME's window manager into ~/.cache/vein-tools/mutter, or $VEIN_TOOLS/mutter. Installs nothing.
set -euo pipefail
T=${VEIN_TOOLS:-$HOME/.cache/vein-tools}; M=$T/mutter; L=$M/usr/lib/x86_64-linux-gnu
mkdir -p "$M"
D=$(mktemp -d "$T/debs.XXX"); trap 'rm -rf "$D"' EXIT
cd "$D"
apt-get download mutter mutter-common mutter-common-bin libmutter-18-0 gnome-desktop3-data gnome-settings-daemon-common \
  libgnome-desktop-4-2t64 libeis1 libxkbregistry0 libcanberra0 libltdl7 libtdb1 libstartup-notification0 libxcb-util1 libxcb-res0
for f in *.deb; do dpkg -x "$f" "$M"; done
missing=$(LD_LIBRARY_PATH=$L:$L/mutter-18 ldd "$M/usr/bin/mutter" "$L/libmutter-18.so.0" | grep 'not found' | sort -u || true)
if [ -n "$missing" ]; then echo "These libraries are missing too:"; echo "$missing"; exit 1; fi
echo "Ready in $M"
