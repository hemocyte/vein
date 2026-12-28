#!/bin/bash
# Drives tabs and splits with a virtual keyboard and mouse, and checks what each step did.
# Run it from the project folder after building Vein and ./tools/ui-test/build.sh:
#   VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/tabs.sh [path to vein]
# Screenshots go to build/ui-test/out.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/out; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); mkdir "$work/sub"; cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
coproc DRIVE { "$root/build/ui-test/drive"; }
SHELL=$work/shell "$vein" 2> "$out/errors" & app=$!
sleep 1.2

failed=0
d() { echo "$*" >&"${DRIVE[1]}"; read -r -t 10 _ <&"${DRIVE[0]}" || { echo "FAIL driver: $*"; exit 2; }; }
key() { d key "$1"; sleep 0.25; }
run() { d type "$1"; d key Return; sleep 0.25; }
# The answer of a command run in the focused pane.
ask() { rm -f "$work/a"; run "$1 > $work/a"; cat "$work/a" 2>/dev/null; }
press() { d move "$1" "$2"; d down; d up; sleep 0.2; }
drag() { d move "$1" "$2"; d down; for i in 1 2 3 4; do d move $(($1 + ($3 - $1) * i / 4)) $(($2 + ($4 - $2) * i / 4)); sleep 0.03; done; d up; sleep 0.3; }
shells() { pgrep -c -P $app; }
shot() { grim -g "0,0 900x600" "$out/$1.png"; }
is() { if [ "$2" = "$3" ]; then echo "ok    $1"; else echo "FAIL  $1: got '$2', expected '$3'"; failed=1; fi; }
differs() { if [ -n "$2" ] && [ "$2" != "$3" ]; then echo "ok    $1"; else echo "FAIL  $1: '$2' is not different"; failed=1; fi; }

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
shot tab
key ctrl+Tab;       is "next tab" "$(ask tty)" "$left"
key alt+2;          is "go to tab 2" "$(ask tty)" "$second"
key ctrl+shift+Tab; is "previous tab" "$(ask tty)" "$left"
press 300 10;       is "a click on a tab" "$(ask tty)" "$second"
press 100 10;       is "a click on the first tab" "$(ask tty)" "$left"

d move 600 314; d down; d move 600 330; key alt+2; d move 600 400; d up; sleep 0.2
is "switching tabs ends a drag" "$(ask tty)" "$second"
run "sleep 0.6; exit"; key alt+1; sleep 0.8
is "a shell that ends in a hidden tab closes it" "$(shells)" 3
is "the tab in front stays" "$(ask tty)" "$left"
key ctrl+shift+t; second=$(ask tty); key alt+1

run "stty -ixon; cat > $work/seen"; key ctrl+q; run "after"; key ctrl+d
is "Ctrl+Q reaches the program" "$(od -An -c "$work/seen" | tr -d ' \n')" '021after\n'
run "seq 1 200"; d move 100 300; shot scroll-before; d scroll -5; sleep 0.4; shot scroll-after
differs "the wheel scrolls" "$(md5sum < "$out/scroll-after.png")" "$(md5sum < "$out/scroll-before.png")"

d hold ctrl+shift+w; sleep 0.25; is "holding the shortcut closes only one pane" "$(shells)" 3
key ctrl+shift+w; key ctrl+shift+w
is "closing the last pane closes the tab" "$(ask tty)" "$second"
is "the tab gets the whole window back" "$(ask "stty size")" "$whole"
shot last
run exit; sleep 0.4
is "leaving the last shell closes the window" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
kill $app 2>/dev/null; wait $app; is "exit code" $? 0
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
