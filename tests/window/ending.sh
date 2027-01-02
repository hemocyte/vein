#!/bin/bash
# How shells and their panes end, and what a full terminal does with a paste. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
printf '#!/bin/bash\nPS1="$ " HISTFILE=%s/history exec bash --norc --noprofile -i\n' "$work" > shell; chmod +x shell
export HOME=$work
# Processes of this run only, by a number that is in no other command.
mine=1080.$$; left() { pgrep -c -x -f "sleep $mine"; }
soon() { for _ in $(seq 40); do [ "$(eval "$1")" = "$2" ] && break; sleep 0.05; done; eval "$1"; }

open; key ctrl+shift+d; run "echo in the pane"; key ctrl+shift+w; is "a shell saves its history when its pane closes" "$(soon 'grep -c "in the pane" history 2>/dev/null' 1)" 1
key ctrl+shift+n; run "nohup sleep $mine >/dev/null 2>&1 &"; key ctrl+shift+w; sleep 0.5; is "a job with nohup goes on" "$(left)" 1; pkill -x -f "sleep $mine"
key ctrl+shift+n; run "sleep $mine"; key ctrl+shift+w; sleep 0.5; key ctrl+shift+w; is "a program without it ends with its pane" "$(soon left 0) $(soon shells 1)" "0 1"

key ctrl+shift+d; run "(sleep $mine; true) &"; run exit
is "a shell that leaves a job behind closes its pane too" "$(soon shells 1)" 1; sleep 0.3
is "and the job goes on" "$(left)" 1; pkill -x -f "sleep $mine"
whole=$(ask "stty size"); key ctrl+shift+d; key ctrl+shift+w; is "the other pane has all the room again" "$(ask "stty size")" "$whole"

# This one ends by nothing but SIGKILL.
printf '#!/bin/bash\ntrap "" HUP TERM INT\nwhile :; do sleep 0.0%s; done\n' "$$" > "stubborn$$"; chmod +x "stubborn$$"
key ctrl+shift+n; run "exec ./stubborn$$"; key ctrl+shift+w; is "a stubborn program doesn't hold the window up" "$(ask 'echo ok')" ok
is "but gets no more than two seconds" "$(sleep 2.2; pgrep -c -f "^/bin/bash ./stubborn$$\$")" 0

key ctrl+shift+n; run "./stubborn$$"; key ctrl+shift+w; sleep 0.6; key ctrl+shift+w; sleep 2.5; is "one that a shell started goes on, as with nohup" "$(pgrep -c -f "^/bin/bash ./stubborn$$\$")" 1; pkill -9 -f "^/bin/bash ./stubborn$$\$"

# The question goes when it was answered, or it would seem to be about the next pane.
run clear; key ctrl+shift+d; run clear; sleep 0.4; key ctrl+shift+Left; run "sleep $mine"; d move 700 300; sleep 0.3; before=$(pixel 4 590)
key ctrl+shift+w; differs "a question before a program ends" "$(pixel 4 590)" "$before"; sleep 0.5
key ctrl+shift+w; sleep 0.2; is "goes with its answer" "$(shells) $(pixel 4 590)" "1 $before"; shot answered

# 4 MB fit in the queue of a program that doesn't read, and only raw, as the kernel drops overlong lines. printf can set a clipboard of 12 KB.
run 'printf "\e]52;c;%s\a" "$(head -c 12000 /dev/zero | tr "\0" x | base64 -w0)"'
run "stty raw -echo; sleep $mine"; bar=$(part "8,574 500x24"); for _ in $(seq 400); do d key ctrl+shift+v; done; sleep 0.5; shot paste
is "a paste that doesn't fit ends no program" "$(left) $(shells)" "1 1"
differs "and there is a message about it" "$(part "8,574 500x24")" "$bar"
kill -9 $app; wait $app 2>/dev/null; is "a killed Vein takes its programs along" "$(soon left 0)" 0

rm -f history; open; run "echo with the window"; key ctrl+shift+n; run "echo in a second tab"; key ctrl+shift+q; wait $app 2>/dev/null
is "all shells save their history when the window closes" "$(grep -c "with the window\|in a second tab" history)" 2
is "nothing on standard error" "$(cat "$out/errors")" ""
pkill -x -f "sleep $mine"
exec {DRIVE[1]}>&-
exit $failed
