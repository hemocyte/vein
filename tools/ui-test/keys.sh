#!/bin/bash
# Shortcuts of one's own from the settings file, which also change while Vein runs. Run it like tabs.sh.
# Needs jq.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/keys; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
export XDG_CONFIG_HOME=$work/conf SHELL=$work/shell HOME=$work; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$(dirname "$conf")"
source "$root/tools/ui-test/lib.sh"
save() { printf '%b' "$1" > "$conf"; sleep 1.6; }
title() { sleep 0.2; swaymsg -t get_tree | jq -r '.. | objects | select(.pid? == '$app') | .name' | head -1; }
# gets WHAT EXPECTED KEY   what a program gets from a key
gets() { rm -f got; run "stty -echo -icanon -isig -ixon -iexten; head -c 1 > got; stty sane"; d key "$3"; sleep 0.3; is "$1" "$(od -An -tx1 < got | tr -d ' \n')" "$2"; }

printf '[keys]\nnew_tab = "alt+t"\nsplit_beside = "f9"\ncopy = "alt+c"\npaste = "shift+insert"\nsearch = "ctrl+slash"\n' > "$conf"
"$vein" 2>> "$out/errors" & app=$!; sleep 1.2
shot wrong; differs "a wrong name shows a message" "$(pixel 100 580)" "$(pixel 100 300)"
save '[keys]\nnew_tab = "alt+t"\nsplit_beside = "f9"\ncopy = "alt+c"\npaste = "shift+insert"\nsearch = "ctrl+/"\ngo_to_tab = "ctrl"\nclose_window = "alt+f4"\nsidebar = ""\n[colors]\ncursor = "#ff0000"\n'
is "the message is gone" "$(pixel 100 580)" "$(pixel 100 300)"
key alt+t; is "a tab with Alt+T" "$(shells)" 2
gets "the usual one goes to the program" 14 ctrl+shift+t; is "and opens nothing" "$(shells)" 2
key F9; is "a split with F9" "$(shells)" 3; key ctrl+shift+w; is "what isn't in the file stays" "$(shells)" 2
run "printf '\e]2;second\a'"; key ctrl+1; run "printf '\e]2;first\a'"; is "Ctrl with a digit" "$(title)" first; key ctrl+2; is "and back" "$(title)" second
gets "Alt with a digit goes to the program" 1b alt+1; run "true"; is "and to no tab" "$(title)" second
run "clear; echo word1"; d move 30 24; d down; d up; d down; d up; sleep 0.2; key alt+c
rm -f pasted; d type "echo "; key shift+Insert; run " > pasted"; is "copying and pasting" "$(cat pasted)" word1
d type "echo a"; key ctrl+shift+v; run " > pasted"; is "the usual keys paste nothing" "$(cat pasted)" a
run "clear; seq 60"; before=$(grim -g "0,60 900x500" -t ppm - | md5sum); key ctrl+slash; d type 12; sleep 0.3; shot search
differs "searching" "$(grim -g "0,60 900x500" -t ppm - | md5sum)" "$before"; key Escape
gets "a shortcut that is off goes to the program" 13 ctrl+shift+s
gets "Ctrl+Shift+Q too, when closing has other keys" 11 ctrl+shift+q; is "and closes nothing" "$(shells)" 2
save ''; key ctrl+shift+t; is "without the settings the usual ones are back" "$(shells)" 3
save '[keys]\nclose_window = "alt+f4"\n'; key alt+F4; for _ in $(seq 20); do kill -0 $app 2>/dev/null || break; sleep 0.1; done
is "closing the window" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
is "nothing on standard error" "$(cat "$out/errors")" ""
kill $app 2>/dev/null
exec {DRIVE[1]}>&-
exit $failed
