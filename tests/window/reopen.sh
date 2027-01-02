#!/bin/bash
# Closes tabs in every way and opens them again. The sidebar is hidden unless a step is about it, because then Vein
# reads the folders only when it has to. Run it like tabs.sh. reopen-order.sh has the places of the tabs.
source "$(dirname "$0")/lib.sh"
mkdir -p "$work/home" "$work/one" "$work/two" "$work/six"
export HOME=$work/home XDG_STATE_HOME=$work/state; no_sidebar
reopen() { key ctrl+shift+t; sleep 0.2; }
name() { run "printf '\e]2;$1\a'"; }
here() { basename "$(ask pwd)"; }

open; name first; first=$(ask tty)
run "stty -icanon -echo; head -c 1 | od -An -c > $work/seen; stty sane"; key ctrl+shift+t; sleep 0.2
is "with nothing to open the key goes to the program" "$(tr -d ' \n' < "$work/seen")" 024

key ctrl+shift+n; run "cd $work/one"; key ctrl+shift+w; reopen
is "a tab closed with the shortcut comes back in its folder" "$(here) $(shells)" "one 2"
differs "with a new shell" "$(ask tty)" "$first"
# Right after the folder changed, and sooner than Vein reads it for the sidebar.
run "cd $work/two"; run exit; reopen; is "one that ended with exit too" "$(here) $(shells)" "two 2"
run "cd $work/six"; key ctrl+d; reopen; is "and with Ctrl+D" "$(here) $(shells)" "six 2"
run "cd $work/one"; kill -9 "$(ask 'echo $$')"; sleep 0.3; reopen; is "and one whose shell was killed" "$(here) $(shells)" "one 2"
mkdir "$work/gone"; run "cd $work/gone"; key ctrl+shift+w; rmdir "$work/gone"; reopen; shot gone
is "a folder that is gone becomes the home folder" "$(here) $(shells)" "home 2"

run "cd $work/one"; name left; key ctrl+shift+d; run "cd $work/two"; name right; key ctrl+shift+e; run "cd $work/six"; name below
key ctrl+shift+Up; half=$(ask "stty size"); drag 450 300 300 300; size=$(ask "stty size"); differs "three panes of other sizes" "$size" "$half"
# Naming a tab shows the sidebar.
key ctrl+shift+r; d type mine; key Return; cross 2; is "the cross closes all panes" "$(shells)" 1
key ctrl+shift+s; sleep 0.3; reopen; shot splits
is "the splits come back" "$(shells) $(here) $(ask "stty size")" "4 two $size"
is "with the name of the user" "$(window)" mine
key ctrl+shift+Down; is "and the folder below" "$(here)" six; key ctrl+shift+Left; is "and on the left" "$(here)" one
key ctrl+shift+w; key ctrl+shift+w; is "a pane of a split" "$(shells)" 2; reopen; is "doesn't come back" "$(shells)" 2
quit

# The program of this tab ends with a key that isn't Enter, and was the first thing in it.
cd "$work/six"; "$vein" -e bash -c 'echo hi; read -rsn 1' 2>> "$out/errors" & app=$!; opened; cd "$work"
key ctrl+shift+n; run "cd $work/one"; key alt+1; key q; is "a program that ends" "$(shells)" 1; reopen; is "leaves its folder" "$(here) $(shells)" "six 2"
quit
finish
