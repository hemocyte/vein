#!/bin/bash
# Looks at the memory that long histories take, and whether the text is still there after Vein packed it.
# Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
export HOME=$work
"$vein" 2>> "$out/errors" & app=$!; opened
own() { awk '/^Private_Dirty/{print int($2 / 1000)}' /proc/$app/smaps_rollup; }
# Seconds until less than $1 MB is in use, or "no" after $2 seconds.
below() { for i in $(seq $(($2 * 5))); do [ "$(own)" -lt "$1" ] && { echo yes; return; }; sleep 0.2; done; echo "no, $(own) MB after $2 s"; }
spent() { awk '{s += $1} END {print int(s / 1000000)}' /proc/$app/task/*/schedstat; }
# Without the scroll bar, which comes and goes.
text() { shot "$1"; grim -g "0,0 870x560" -t ppm - | md5sum; }
to_top() { d move 450 300; for i in $(seq 60); do d scroll -400; done; sleep 0.4; }
seq -f 'line %.0f of a long text, with some more words to make it wide enough for this window' 10000 > long

# The usual memory, with nothing in the history.
key ctrl+shift+t; key ctrl+shift+w; few=$(($(own) + 5))
run 'cat long; printf "\e[?25l"'; sleep 0.5; end=$(text end); to_top; top=$(text top); differs "it scrolls to the top" "$top" "$end"
full=$(own); is "a long history takes room" "$([ "$full" -gt $((few + 2)) ] && echo yes || echo "no, $full MB")" yes
key ctrl+shift+t; is "a hidden tab is packed within two seconds" "$(below $few 2)" yes
sleep 1; a=$(spent); sleep 1; b=$(($(spent) - a)); is "then Vein sleeps" "$([ $b -lt 40 ] && echo yes || echo "no, $b ms in a second")" yes
key alt+1; is "the top is still there" "$(text packed-top)" "$top"
for i in $(seq 60); do d scroll 400; done; sleep 0.4; is "and the end" "$(text packed-end)" "$end"
to_top; is "and the top again" "$(text again)" "$top"
key ctrl+shift+w

run 'cat long; while :; do echo more; sleep 0.2; done'; key ctrl+shift+t
is "a hidden tab that goes on printing is packed too" "$(below $few 5)" yes
key alt+1; key ctrl+c; is "the shell still answers" "$(ask 'echo ok')" ok
kill $app; wait $app 2>/dev/null
finish
