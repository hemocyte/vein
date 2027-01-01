#!/bin/bash
# Drives tabs and splits with a virtual keyboard and mouse, and checks what each step did.
# Run it from the project folder after building Vein and scripts/lib/build-driver.sh:
#   VEIN_SIZE=900x600 scripts/compositor.sh tests/window/tabs.sh [path to vein]
# Screenshots go to build/window/tabs.
source "$(dirname "$0")/lib.sh"
mkdir "$work/sub"
"$vein" 2> "$out/errors" & app=$!
opened

run "cd sub"; left=$(ask tty); whole=$(ask "stty size")
is "one shell at start" "$(shells)" 1
key ctrl+shift+d; right=$(ask tty)
differs "split right gives a new shell" "$right" "$left"
is "a split opens in the same folder" "$(ask pwd)" "$work/sub"
key ctrl+shift+e; below=$(ask tty)
differs "split down gives a new shell" "$below" "$right"
is "three shells" "$(shells)" 3
shot splits
key ctrl+shift+Left;  is "focus left" "$(ask tty)" "$left"
key ctrl+shift+Right; key ctrl+shift+Down; is "focus right and down" "$(ask tty)" "$below"
key ctrl+shift+Up;    is "focus up" "$(ask tty)" "$right"

press 100 300; is "a click focuses a pane" "$(ask tty)" "$left"
before=$(ask "stty size"); drag 450 300 300 300; after=$(ask "stty size")
differs "dragging a divider resizes" "$after" "$before"
is "the pane is narrower" "$([ "${after#* }" -lt "${before#* }" ] && echo yes)" yes
is "a drag keeps the focus" "$(ask tty)" "$left"
shot dragged

key ctrl+shift+t; second=$(ask tty)
differs "new tab gives a new shell" "$second" "$left"
is "a tab opens in the same folder" "$(ask pwd)" "$work/sub"
is "a second tab takes no room" "$(ask "stty size")" "$whole"
shot tab
key ctrl+Tab;       is "next tab" "$(ask tty)" "$left"
key alt+2;          is "go to tab 2" "$(ask tty)" "$second"
key ctrl+shift+Tab; is "previous tab" "$(ask tty)" "$left"

d move 600 300; d down; d move 600 330; key alt+2; d move 600 400; d up; sleep 0.2
is "switching tabs ends a drag" "$(ask tty)" "$second"
run "sleep 0.6; exit"; key alt+1; sleep 0.8
is "a shell that ends in a hidden tab closes it" "$(shells)" 3
is "the tab in front stays" "$(ask tty)" "$left"
key ctrl+shift+t; second=$(ask tty); key alt+1

run "stty -ixon; cat > $work/seen"; key ctrl+q; run "after"; key ctrl+d
is "Ctrl+Q reaches the program" "$(od -An -c "$work/seen" | tr -d ' \n')" '021after\n'
run "seq 1 200"; d move 100 300; bottom=$(part "18,20 100x400"); d scroll -5; sleep 0.4; shot scrolled
differs "the wheel scrolls" "$(part "18,20 100x400")" "$bottom"
# A program that uses the mouse hears of every line.
run "printf '\e[?1000;1006h'; stty -echo -icanon; timeout 1 cat > $work/lines; stty sane; printf '\e[?1000;1006l'"
d scroll 1; sleep 1.2; is "three lines at a step" "$(grep -ao '<65;' "$work/lines" | wc -l)" 3

d hold ctrl+shift+w; sleep 0.25; is "holding the shortcut closes only one pane" "$(shells)" 3
# On this keyboard + is Shift with =.
usual=$(ask "stty size"); key ctrl+shift+plus; larger=$(ask "stty size"); differs "larger text" "$larger" "$usual"
key ctrl+equal; key ctrl+minus; is "and smaller" "$(ask "stty size")" "$larger"; key ctrl+0
key ctrl+shift+w; key ctrl+shift+w
is "closing the last pane closes the tab" "$(ask tty)" "$second"
is "the pane that is left gets the whole window" "$(ask "stty size")" "$whole"
shot last
mkdir "$work/locked"; run "cd $work/locked; chmod 0 ."
key ctrl+shift+t; shot locked; is "a tab from a folder that nobody may enter opens in the home folder" "$(ask pwd) $(ask tty | grep -cv "$second")" "$(realpath ~) 1"; run exit
key ctrl+shift+d; is "and a split too" "$(ask pwd) $(ask tty | grep -cv "$second")" "$(realpath ~) 1"; run exit
right() { part "870,20 20x540"; }
run "clear; seq 1 200"; d move 300 580; sleep 2; thin=$(right); d move 887 300; sleep 0.4; differs "the scroll bar grows under the pointer" "$(right)" "$thin"
shot scroll-bar; d move 300 580; sleep 2; is "and not when that is gone" "$(right)" "$thin"
run exit; sleep 0.4
is "leaving the last shell closes the window" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
kill $app 2>/dev/null; wait $app; is "exit code" $? 0
finish
