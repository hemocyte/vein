# Shared by the scripts in this folder. Makes a folder to work in, $work, with a plain shell, and $out in
# build/window for screenshots, called after the script unless that sets $out before. The script starts Vein, and $app is its process.
set -u
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/window/${out:-$(basename "$0" .sh)}; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec /bin/bash --norc --noprofile -i\n' > shell; chmod +x shell; export SHELL=$work/shell
# Vein shows the sidebar until the user hides it. The tests start without it, so that the first pane is at the
# left edge, and show it when they need it. Call this again after another XDG_STATE_HOME.
no_sidebar() { mkdir -p "$XDG_STATE_HOME/vein"; echo '{"sidebar": false}' > "$XDG_STATE_HOME/vein/tabs.json"; }
no_sidebar
coproc DRIVE { "$root/build/window/drive"; }
failed=0
d() { echo "$*" >&"${DRIVE[1]}"; read -r -t 10 _ <&"${DRIVE[0]}" || { echo "FAIL driver: $*"; exit 2; }; }
key() { d key "$1"; sleep 0.25; }
run() { d type "$1"; d key Return; sleep 0.25; }
# The answer of a command run in the focused pane.
ask() {
  rm -f "$work/a"; d type "$1 > $work/a"; d key Return
  for _ in $(seq 100); do [ -s "$work/a" ] && break; sleep 0.02; done
  sleep 0.05; cat "$work/a" 2>/dev/null
}
# A picture of a part of the window, to compare. The cursor blinks, so leave that out.
part() { grim -g "$1" -t ppm - | md5sum; }
press() { d move "$1" "$2"; d down; d up; sleep 0.2; }
# The pause after the button is for dragging the window. A step that comes before the compositor knows of it is lost.
drag() { d move "$1" "$2"; d down; sleep 0.05; for i in 1 2 3 4; do d move $(($1 + ($3 - $1) * i / 4)) $(($2 + ($4 - $2) * i / 4)); sleep 0.03; done; d up; sleep 0.3; }
# With VEIN_OWN_BUTTONS=1 the rows start lower, below the window buttons.
lower=$((${VEIN_OWN_BUTTONS:+1}0 / 10 * 28))
# Places in row $1 of the sidebar, counted from 1. They also fit below the gap after the pinned tabs.
at_row() { echo "90 $(($1 * 48 - 10 + lower))"; }
at_pin() { echo "205 $(($1 * 48 - 22 + lower))"; }
at_cross() { echo "205 $(($1 * 48 + lower))"; }
row() { press $(at_row "$1"); }
pin() { press $(at_pin "$1"); }
cross() { press $(at_cross "$1"); }
pixel() { grim -g "$1,$2 1x1" -t ppm - | tail -c 3 | od -An -tx1 | tr -d ' \n'; }
shells() { pgrep -c -P $app; }
shot() { grim -g "0,0 900x600" "$out/$1.png"; }
is() { if [ "$2" = "$3" ]; then echo "ok    $1"; else echo "FAIL  $1: got '$2', expected '$3'"; failed=1; fi; }
differs() { if [ -n "$2" ] && [ "$2" != "$3" ]; then echo "ok    $1"; else echo "FAIL  $1: '$2' is not different"; failed=1; fi; }
# Waits until the window of $app is there, ten seconds at most, and then for the shell and the first frames.
# The first start on a slow computer can take seconds, and keys pressed before that are lost.
opened() { for _ in $(seq 200); do swaymsg -t get_tree | grep -q "\"pid\": $app," && break; sleep 0.05; done; sleep 1; }
open() { "$vein" 2>> "$out/errors" & app=$!; opened; }
quit() { key ctrl+shift+q; wait $app 2>/dev/null; }
# What the title bar says.
window() { sleep 0.1; swaymsg -t get_tree | jq -r '.. | objects | select(.pid? == '$app') | .name' | head -1; }
finish() { is "nothing on standard error" "$(cat "$out/errors")" ""; exec {DRIVE[1]}>&-; exit $failed; }
