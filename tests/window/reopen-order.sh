#!/bin/bash
# Closes several tabs and looks at the places where they come back, with pinned and sleeping ones. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
mkdir -p "$work/home" "$work/two"
export HOME=$work/home XDG_STATE_HOME=$work/state; file=$XDG_STATE_HOME/vein/tabs.json; no_sidebar
reopen() { key ctrl+shift+t; sleep 0.2; }
name() { run "printf '\e]2;$1\a'"; }
here() { basename "$(ask pwd)"; }
# The names of the pinned tabs in the file.
saved() { sleep 0.3; python3 -c 'import json, sys; print(*[t["name"] for t in json.load(open(sys.argv[1]))["tabs"]])' "$file"; }

open; name first
for i in a b c d; do key ctrl+shift+n; name $i; done
key alt+3; key ctrl+shift+w; key alt+3; key ctrl+shift+w; key alt+1; is "two tabs in the middle are closed" "$(shells)" 3
d hold ctrl+shift+t; sleep 0.3; is "holding the key opens one" "$(shells)" 4; is "the last one" "$(window)" c
reopen; key alt+3; is "then the one before, in its old place" "$(window) $(shells)" "b 5"
key alt+4; is "with the other one after it" "$(window)" c
key alt+5; key ctrl+shift+w; key alt+1; for _ in 1 2; do key alt+2; key ctrl+shift+w; done; key alt+2; key ctrl+shift+w; is "one tab is left" "$(window) $(shells)" "first 1"
for _ in 1 2 3 4; do reopen; done; key alt+5; is "all come back" "$(window) $(shells)" "d 5"
key ctrl+shift+w; for _ in 1 2 3; do key alt+2; key ctrl+shift+w; done
for i in $(seq 12); do key ctrl+shift+n; name "n$i"; done; for _ in $(seq 12); do key ctrl+shift+w; done
for _ in $(seq 12); do reopen; done; is "ten tabs come back" "$(shells) $(window)" "11 n10"
for _ in $(seq 9); do key ctrl+shift+w; done; is "two are left" "$(shells)" 2
# With both of them pinned, the third place of the others is gone.
name other; key ctrl+shift+n; name last; key ctrl+shift+w; key alt+1; key ctrl+shift+p; key alt+2; key ctrl+shift+p
reopen; key alt+1; key alt+3; is "without its old place a tab goes to the end" "$(window) $(shells) $(saved)" "last 3 first other"
key alt+1; key ctrl+shift+p; key alt+1; key ctrl+shift+p
quit

open; for i in a b c; do name $i; key ctrl+shift+p; key ctrl+shift+n; done; name plain
key alt+2; run "cd $work/two"; key ctrl+shift+w; is "a pinned tab goes" "$(saved)" "a c"
reopen; is "and comes back pinned, in its place" "$(window) $(saved)" "b a b c"
quit; open; key alt+2; is "also after the next start" "$(window) $(here)" "b two"
key alt+1; run exit; sleep 0.2; key ctrl+shift+s; pin 1; is "a sleeping tab goes with its pin" "$(saved)" "b c"
reopen; is "and comes back with it" "$(window) $(saved)" "a a b c"; shot pinned
run exit; cross 1; is "the cross closes a sleeping tab" "$(saved)" "b c"; reopen; is "which comes back too" "$(window) $(saved)" "a a b c"
quit
finish
