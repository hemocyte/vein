#!/bin/bash
# Drags tabs and the edge of the sidebar, and starts Vein again to see what comes back. Run it like
# tabs.sh. Needs jq.
source "$(dirname "$0")/lib.sh"
export HOME=$work XDG_STATE_HOME=$work/state; file=$XDG_STATE_HOME/vein/tabs.json; no_sidebar
name() { key ctrl+shift+r; d type "$1"; key Return; }
width() { jq '.width | round' "$file"; }
saved() { sleep 0.1; jq -r '[.tabs[].given] | join(" ")' "$file"; }
# The names of the first $1 tabs, from top to bottom. Ends in the first one.
order() { local i all=""; for i in $(seq "$1" -1 1); do key alt+$i; all="$(window) $all"; done; echo "${all% }"; }
move() { drag $(at_row "$1") $(at_row "$2"); }
columns() { run "stty size > size"; cut -d' ' -f2 size; }

open; key ctrl+shift+s; name a; key ctrl+shift+n; name b; key ctrl+shift+n; name c; key ctrl+shift+n; name d
move 1 3; is "a tab dragged down" "$(window)" a; order 4 > got; is "has a new place" "$(cat got)" "b c a d"
move 4 1; is "a tab dragged up" "$(window)" d; order 4 > got; is "has one too" "$(cat got)" "d b c a"
drag $(at_row 2) 90 590; order 4 > got; is "dragged past the end it is the last" "$(cat got)" "d c a b"
key alt+1; set -- $(at_row 2); d move $1 $2; d down; d move $1 $(($2 + 2)); d up; sleep 0.3; is "a click that shakes is still a click" "$(window)" c
order 4 > got; is "and moves nothing" "$(cat got)" "d c a b"
key alt+4; key ctrl+shift+p; key alt+4; key ctrl+shift+p; is "two pins" "$(saved)" "b a"
move 2 1; is "a pinned tab dragged up is saved there" "$(saved)" "a b"; shot pinned
move 1 4; order 4 > got; is "it stays among the pinned ones" "$(cat got) $(saved)" "b a d c b a"
move 4 1; order 4 > got; is "and the others stay below" "$(cat got)" "b a c d"
set -- $(at_row 3); d move $1 $2; d down; d move $1 $(($2 + 20)); sleep 0.1; shot moving
d down right; d move $(at_row 4); d up right; d move $1 $(($2 + 5)); d up; sleep 0.3; order 4 > got; is "another button ends no drag" "$(cat got)" "b a c d"
d move $1 $2; d down; d move $1 $(($2 + 20)); sleep 0.1
key ctrl+shift+n; name e; d up; is "a shortcut ends a drag" "$(window)" e; key ctrl+shift+w

before=$(columns); drag 224 300 324 300; after=$(columns); shot wide
is "the edge makes the sidebar wider" "$([ "$after" -lt $((before - 8)) ] && echo yes)" yes
is "which is saved" "$(width)" 320
drag 324 300 20 300; is "it has a smallest width" "$(width)" 120; shot small
drag 124 300 800 300; is "and leaves room for the panes" "$(width)" 405
drag 409 300 254 300; key ctrl+shift+s; key ctrl+shift+s; sleep 0.2; is "hiding it keeps the width" "$(width)" 250
press 257 300; sleep 0.2; is "a click beside the edge is no drag" "$(width)" 250
quit; open; is "a new start has the order and the width" "$(saved) $(width)" "b a 250"; shot again
is "with one shell" "$(shells)" 1
move 1 2; is "dragging a tab that sleeps starts no shell" "$(shells) $(saved)" "1 a b"
row 1; is "a click does" "$(shells) $(window)" "2 a"
quit
finish
