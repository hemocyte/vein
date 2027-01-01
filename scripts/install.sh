#!/bin/bash
# Builds Vein and installs it for you alone, with an icon in the app menu. No sudo needed. A Vein that is
# open goes on, and the next one you open is the new one.
# Usage: scripts/install.sh | scripts/install.sh PROGRAM (installs that one) | scripts/install.sh --remove
set -euo pipefail
from=${1:-build/vein}
case $from in --remove|/*|build/vein) ;; *) from=$PWD/$from ;; esac
cd "$(dirname "$0")/.."
if [ "$(uname)" != Linux ]; then echo "This only works on Linux. On a Mac, build/vein has to do for now." >&2; exit 1; fi
bin=$HOME/.local/bin; data=${XDG_DATA_HOME:-$HOME/.local/share}
program=$bin/vein; entry=$data/applications/vein.desktop; icon=$data/icons/hicolor/scalable/apps/vein.svg

if [ "${1:-}" = --remove ]; then
  rm -f "$program" "$entry" "$icon"
  echo "Removed Vein. Your settings in ~/.config/vein and your pinned tabs in ~/.local/state/vein are still there."
  exit
fi

# Puts standard input at $1 with the rights $2, in one step, so that nobody ever sees half a file.
put() {
  mkdir -p "$(dirname "$1")"
  local new; new=$(mktemp "$1.XXXXXX")
  { cat > "$new" && chmod "$2" "$new" && mv -f "$new" "$1"; } || { rm -f "$new"; return 1; }
}
[ $# -gt 0 ] || scripts/build
"$from" --version > /dev/null
put "$icon" 644 < packaging/vein.svg
sed "s|@program@|$program|" packaging/vein.desktop | put "$entry" 644
# GNOME looks for new icons when the folder changes.
touch "$data/icons/hicolor"
# The program goes last, and nothing after it may fail. When this script fails, `vein update` says that the update
# failed, and then the old program has to be there still.
put "$program" 755 < "$from"

echo "Installed $("$program" --version) in $program. Vein is in the app menu now."
case ":$PATH:" in *":$bin:"*) ;; *) echo "To start it by typing vein, log out and in once, or add $bin to your PATH." ;; esac
has() { [ -n "$(fc-list "$1" family 2>/dev/null)" ]; }
missing=()
has ":family=DejaVu Sans" || missing+=(fonts-dejavu-core)
has ":family=DejaVu Sans Mono" || missing+=(fonts-dejavu-mono)
has ":color=true" || missing+=(fonts-noto-color-emoji)
if [ ${#missing[@]} -gt 0 ]; then echo "Some signs show as boxes without these fonts: sudo apt install ${missing[*]}"; fi
