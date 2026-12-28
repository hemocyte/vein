# Shared by the scripts in this folder. Expects $root and $app, and $work for the answers of ask.
coproc DRIVE { "$root/build/ui-test/drive"; }
failed=0
d() { echo "$*" >&"${DRIVE[1]}"; read -r -t 10 _ <&"${DRIVE[0]}" || { echo "FAIL driver: $*"; exit 2; }; }
key() { d key "$1"; sleep 0.25; }
run() { d type "$1"; d key Return; sleep 0.25; }
# The answer of a command run in the focused pane.
ask() { rm -f "$work/a"; run "$1 > $work/a"; cat "$work/a" 2>/dev/null; }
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
