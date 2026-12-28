#!/bin/bash
# Presses the window buttons that Vein draws when the desktop has no title bar, and drags the edges of
# the window. sway has one, so
# VEIN_OWN_BUTTONS=1 asks for them. Run it like tabs.sh. Needs jq.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/buttons; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
source "$root/tools/ui-test/lib.sh"
export HOME=$work SHELL=$work/shell
open() { WAYLAND_DEBUG=1 VEIN_OWN_BUTTONS=1 "$vein" 2> "$out/calls" & app=$!; sleep 1; }
# A drag that waits after the press, because the compositor has to hear from Vein before the window moves.
pull() { d move "$1" "$2"; d down; sleep 0.1; for i in 1 2 3 4; do d move $(($1 + ($3 - $1) * i / 4)) $(($2 + ($4 - $2) * i / 4)); sleep 0.03; done; d up; sleep 0.3; }
where() { swaymsg -t get_tree | jq -r '.. | objects | select(.pid? == '$app') | "\(.rect.x) \(.rect.y)"' | head -1; }
# How often Vein asked the compositor for $1.
asked() { grep -c -- "-> xdg_toplevel.*\.$1(" "$out/calls"; }

open; key ctrl+shift+t; second=$(ask tty); key alt+1; first=$(ask tty)
pull 450 6 550 56; is "the ground at the top moves the window" "$(where)" "100 50"
pull 550 56 450 6; is "and back" "$(where)" "0 0"
press 450 300; is "and Vein goes on" "$(ask tty)" "$first"
key ctrl+shift+d; pull 450 300 350 300; is "a gap between panes doesn't" "$(where)" "0 0"; key ctrl+shift+w
press 24 20; is "without the sidebar there is no button" "$(ask tty)" "$first"

key ctrl+shift+s; shot buttons; d move 42 20; sleep 0.2; shot hover
press 90 64; press 90 114; is "the rows are below the buttons" "$(ask tty)" "$second"
pull 100 400 160 440; is "the empty sidebar moves the window" "$(where)" "60 40"
pull 160 440 100 400; is "and back again" "$(where)" "0 0"
pull 120 20 150 40; is "so does the room beside the buttons" "$(where)" "30 20"; pull 150 40 120 20
is "nothing was hidden or enlarged so far" "$(asked set_minimized)$(asked set_maximized)" 00
press 42 20; is "the second button hides" "$(asked set_minimized)$(asked set_maximized)" 10
press 60 20; is "the third enlarges" "$(asked set_minimized)$(asked set_maximized)" 11
is "and Vein still goes on" "$(ask tty)" "$second"
press 24 20; sleep 0.3; is "the first closes" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
kill $app 2>/dev/null; wait $app; is "exit code" $? 0

# The place and the size of the window. The opposite side has to stay where it is.
box() { sleep 0.2; swaymsg -t get_tree | jq -r '.. | objects | select(.pid? == '$app') | "\(.rect.x) \(.rect.y) \(.rect.width) \(.rect.height)"' | head -1; }
open; key ctrl+shift+s; before=$(ask "stty size")
swaymsg -q '[title=".*"] move position 150 150'; is "the window stands free" "$(box)" "150 150 900 600"
pull 1048 400 1108 400; is "the right side" "$(box)" "150 150 960 600"
pull 600 748 600 778; is "the bottom" "$(box)" "150 150 960 630"
pull 152 400 112 400; is "the left side" "$(box)" "110 150 1000 630"
pull 600 151 600 121; is "the top" "$(box)" "110 120 1000 660"
pull 1108 778 1048 718; is "the corner at the bottom right" "$(box)" "110 120 940 600"
pull 111 121 151 141; is "the corner at the top left" "$(box)" "150 140 900 580"
pull 1048 142 1088 122; is "the corner at the top right" "$(box)" "150 120 940 600"
pull 152 718 132 738; is "the corner at the bottom left" "$(box)" "130 120 960 620"
after=$(ask "stty size"); is "the shell knows the new size" "$([ "${after% *}" -ge "${before% *}" ] && [ "${after#* }" -gt "${before#* }" ] && echo yes)" yes
is "the shapes of the pointer" "$(grep -oE 'device_v1#[0-9]+\.set_shape\([0-9]+, (1[89]|2[0-5])\)' "$out/calls" | grep -oE '[0-9]+\)$' | sort -u | tr -d '\n')" "18)19)20)21)22)23)24)25)"
d move 600 400; sleep 0.2; is "and the usual one elsewhere" "$(grep -oE 'set_shape\([0-9]+, [0-9]+\)' "$out/calls" | tail -1 | grep -oE '[0-9]+\)$')" "1)"
pull 1088 738 140 130; small=$(box); is "it can't get too small" "${small#* * }" "240 140"
kill $app; wait $app 2>/dev/null

WAYLAND_DEBUG=1 "$vein" 2> "$out/calls" & app=$!; sleep 1
key ctrl+shift+s; shot none; pull 450 6 550 56; pull 899 300 850 300; pull 100 400 160 440
is "with a title bar the ground moves nothing" "$(where) $(asked move)$(asked resize)" "0 0 00"
press 24 20; is "and there are no buttons" "$(ask echo\ ok)" ok
kill $app; wait $app 2>/dev/null
exec {DRIVE[1]}>&-
exit $failed
