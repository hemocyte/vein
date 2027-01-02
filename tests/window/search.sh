#!/bin/bash
# Searches in what was printed. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
export HOME=$work
"$vein" 2>> "$out/errors" & app=$!; opened
# A picture of the text, without the search field.
text() { shot "$1"; grim -g "0,60 ${2:-900}x540" -t ppm - | md5sum; }

run 'for i in $(seq 80); do echo line $i needle$((i % 20)); done'; end=$(text end)
key ctrl+shift+f; d type needle7; sleep 0.2; key Escape; is "it stays at the end, where the newest one is" "$(text stays)" "$end"
key ctrl+shift+f; d type needle7; sleep 0.2; first=$(text first); differs "it finds something" "$first" "$end"
key Return; second=$(text second); differs "Enter goes to an older one" "$second" "$first"
key shift+Return; differs "Shift+Enter goes back" "$(text back)" "$second"; key Return; is "and Enter there again" "$(text again)" "$second"; key shift+Return
# There are four: 67, 47, 27 and 7. The last lines are still on the screen with the first match.
key Return; key Return; key Return; differs "a match further up" "$(text last)" "$second"
key Return; is "after the oldest comes the newest" "$(text around)" "$first"
key Escape; key ctrl+shift+f; d type "line 80"; sleep 0.2; key Escape; is "the newest one is where one was" "$(text bottom)" "$end"; key ctrl+shift+f; d type 7
key BackSpace; d type "x"; none=$(text none); key Escape; key ctrl+shift+f; key Escape
run "clear; echo needle7"; d move 30 24; d down; d up; d down; d up; key ctrl+shift+c
run 'clear; for i in $(seq 80); do echo line $i needle$((i % 20)); done'; press 600 300; key ctrl+shift+f; d type needle7; sleep 0.2; typed=$(text typed); key Escape
key ctrl+shift+f; key ctrl+shift+v; sleep 0.2; is "a pasted word starts at the newest one too" "$(text pasted)" "$typed"; key Escape
is "the shell got none of it" "$(ask 'echo ok')" ok
run clear; printf 'one æble\ntwo\n' > list; run "cat list"; key ctrl+shift+d; run "clear; cat list"; left=$(text left 440)
key ctrl+shift+f; d type "two"; sleep 0.2; is "only the pane with the focus is searched" "$(text split 440)" "$left"; key Escape
key ctrl+shift+Left; key ctrl+shift+f; d type "two"; sleep 0.2; differs "and the other one after a change" "$(text other 440)" "$left"
key ctrl+shift+n; is "a new tab is not in a search" "$(ask 'echo new')" new
key alt+1; key Escape; is "and the first one goes on" "$(ask 'echo ok')" ok

# A search stays open while its tab is hidden.
run "clear; (sleep 1.2; echo nee''dle) &"; key ctrl+shift+f; d type needle; key alt+2; sleep 1.5; key alt+1; sleep 0.2; back=$(text back)
key BackSpace; d type e; sleep 0.2; is "a search finds what came while the tab was hidden" "$back" "$(text anew)"; key Escape
run "seq -f '%g word word word word word word word word' 20000; while sleep 0.02; do echo more; done"; sleep 0.5; key ctrl+shift+f; d type word; key alt+2
ticks() { awk '{ print $14 + $15 }' /proc/$app/stat; }
from=$(ticks); sleep 3; took=$(($(ticks) - from)); echo "$took hundredths of a second in three"
is "and takes no time until then" "$([ "$took" -le 15 ] && echo yes || echo "no, $took hundredths")" yes
key alt+1; key Escape; key ctrl+c
key ctrl+shift+q; wait $app 2>/dev/null
finish
