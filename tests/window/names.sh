#!/bin/bash
# Gives tabs names of their own in the sidebar, and checks that the shell sees nothing of it. Run it
# like tabs.sh. Needs jq.
source "$(dirname "$0")/lib.sh"
export HOME=$work XDG_STATE_HOME=$work/state; file=$XDG_STATE_HOME/vein/tabs.json; no_sidebar
saved() { sleep 0.1; jq -r '[.tabs[] | .name + "/" + (.given // "-")] | join(" ")' "$file" 2>&1; }
title() { run "printf '\e]2;$1\a'"; }
twice() { d move $(at_row "$1"); d down; d up; d down; d up; sleep 0.3; }
# Names the tab in front with the shortcut.
call() { key ctrl+shift+r; d type "$1"; key Return; }

open; title first; wide=$(ask "stty size")
is "the window has the title of the tab" "$(window)" first
# Everything the shell gets lands in a file from here on.
d type "stty -echo; cat > typed"; key Return
key ctrl+shift+r; shot open; d type "api server"; shot typed; key Return
is "a name from the shortcut" "$(window)" "api server"; shot named
key ctrl+shift+r; d type "wrong"; key Escape; is "Escape leaves the old name" "$(window)" "api server"
key ctrl+shift+r; key End; d type " 2"; key ctrl+shift+r; is "the shortcut ends it too" "$(window)" "api server 2"
key ctrl+shift+r; key Home; key Delete; key Delete; key BackSpace; key Left; d type "o"; shot edited; key ctrl+z; key Return
is "editing in the middle" "$(window)" "i server 2"
key ctrl+shift+r; key ctrl+c; key End; key ctrl+shift+v; key ctrl+v; key Return
is "copy and paste in the field" "$(window)" "i server 2i server 2i server 2"
key ctrl+shift+r; d type web; d hold Return; is "holding Enter" "$(window)" web
key ctrl+shift+r; d type "x"; key Tab; key Up; key ctrl+l; key alt+x; key F5; key ctrl+d; key Return; is "other keys do nothing" "$(window)" x
call "  "; is "an empty name brings the title back" "$(window)" first
key ctrl+shift+r; key Return
key ctrl+d; run "stty echo"; is "the shell got none of it" "$(od -An -c typed | tr -d ' \n')" ""
differs "the sidebar opens for it" "$(ask "stty size")" "$wide"
title second; is "Enter alone made no name of the title" "$(window)" second
call server; title third; is "a program can't change a name" "$(window)" server

key ctrl+shift+n; title other; twice 1; d type "by mouse"; shot mouse; row 2
is "a click elsewhere keeps the name" "$(window)" other
row 1; is "of the tab that was clicked twice" "$(window)" "by mouse"
twice 1; press 60 $((22 + lower)); press 60 $((22 + lower)); press 45 $((14 + lower)); sleep 0.5; press 60 $((22 + lower)); d type "X"; key Return; is "a click in the field moves the cursor" "$(window | tr -d X) $(window | wc -c)" "by mouse 10"
twice 1; key End; press 60 $((22 + lower)); press 600 300; is "a click on a pane ends it" "$(ask echo\ ok)" ok
twice 2; d type "half"; key ctrl+shift+n; title new; key alt+2; is "a shortcut keeps the name and does its work" "$(window)" half
key alt+1; twice 1; d type "by mouse"; key alt+3; is "Alt with a digit changes the tab" "$(window)" new
run "sleep 0.7; exit"; key alt+1; twice 1; d type "still"; sleep 0.9; d type " here"; key Return
is "another tab may close meanwhile" "$(window)" "still here"
key alt+2; run "sleep 0.7; exit"; twice 2; d type "gone"; sleep 0.9; is "the tab itself may close too" "$(window) $(ask echo\ ok)" "still here ok"

# The pane learns of the focus in the sidebar, and of nothing while the name has it.
run "stty -icanon -echo; printf '\e[?1004h'; cat -v > focus"; twice 1; d type "wi"; "$vein" 2>> "$out/errors" & other=$!; sleep 1.5
swaymsg -q '[pid='$app'] focus'; sleep 0.3; was=$(tail -c 3 focus); d type "de"; key Return; sleep 0.2
is "a name goes on after another window had the focus" "$(window) $was $(tail -c 3 focus)" "wide [[O [[I"; kill $other; wait $other 2>/dev/null
key ctrl+c; run "stty sane; printf '\e[?1004l'"; call "still here"
title auto; key ctrl+shift+p; is "a pinned tab is saved with its name" "$(saved)" "auto/still here"
key ctrl+shift+r; d type later; key Return; is "and with a new one" "$(saved)" "auto/later"
kill -9 $app; wait $app 2>/dev/null; open; shot asleep; row 1; is "it comes back after a kill" "$(window)" later
title more; is "and stays when the shell sets a title" "$(window)" later
run exit; sleep 0.3; shot exited; is "and when the shell ends" "$(saved)" "more/later"; row 1
key ctrl+shift+r; key BackSpace; key Return; is "without the name the title is back" "$(window) $(saved)" "more more/"
key ctrl+shift+r; d type closing; key ctrl+shift+q; wait $app 2>/dev/null; is "closing the window keeps it too" "$(saved)" "more/closing"

python3 -c 'import json; print("s" * 900, end="")' > "$work/long"
open; row 1; key ctrl+shift+r; d type "$(head -c 300 "$work/long")"; shot long; key Return
is "a long name is cut" "$(jq -r '.tabs[0].given | length' "$file")" 200; shot cut; quit
# As Vein wrote it before there were names.
jq -c 'del(.tabs[].given)' "$file" > "$work/old"; cp "$work/old" "$file"; open; row 1
is "a file from before names" "$(window)" more; quit
finish
