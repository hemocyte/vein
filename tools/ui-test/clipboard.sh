#!/bin/bash
# Which programs may put text on the clipboard: only the one in the pane that is used. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
export HOME=$work
# Puts $1 on the clipboard from a script, after $2 seconds.
cat > copy <<'END'
#!/bin/bash
sleep "${2:-0}"; printf '\e]52;c;%s\a' "$(printf %s "$1" | base64 -w0)"
END
chmod +x copy
pasted() { rm -f p; d type "echo "; key ctrl+shift+v; run " > p"; cat p; }
bar() { part "8,574 700x24"; }
open; plain=$(bar)
run "./copy one"; differs "there is a message" "$(bar)" "$plain"; shot message; is "a program copies in the pane that is used" "$(pasted)" one
sleep 5; is "the message goes" "$(bar)" "$plain"
key ctrl+shift+d; key ctrl+shift+Left; run "./copy two 1"; key ctrl+shift+Right; sleep 1.2; shot beside; is "not in the pane beside it" "$(pasted)" one
sleep 4; key ctrl+shift+t; run "./copy three 1"; key ctrl+shift+Tab; sleep 1.2; is "nor in a hidden tab" "$(pasted)" one
first=$app; run "./copy four 2"; open; other=$app; sleep 1.5; app=$first; kill $other; wait $other 2>/dev/null; sleep 0.3; is "nor in a window behind another one" "$(pasted)" one
run "clear; echo word"; d move 470 24; d down; d up; d down; d up; key ctrl+shift+c; is "the user can always copy" "$(pasted)" word
# A program that copies all the time can't push the question before closing away.
run "bash -c 'while :; do ./copy again 0.05; done'"; key ctrl+shift+w; is "a program that copies again and again doesn't stop the question" "$(shells)" 3; sleep 0.8; key ctrl+shift+w; sleep 0.3; is "or the answer to it" "$(shells)" 2
quit
finish
