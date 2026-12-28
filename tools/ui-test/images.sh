#!/bin/bash
# Shows pictures and reads colours off the screen. Run it like tabs.sh. Needs Python.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/images; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
python3 "$root/tools/ui-test/images.py" "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
source "$root/tools/ui-test/lib.sh"
show() { run "clear; cat $1"; sleep "${2:-0.3}"; }
# What a program gets when it sends $1, up to the letter $2.
answer() { ask "printf '$1'; read -rs -d $2 -t 1 x; printf '%q' \"\$x\""; }
ground=171e1b
KITTY_WINDOW_ID=1 VTE_VERSION=7000 SHELL=$work/shell "$vein" 2>> "$out/errors" & app=$!; sleep 1.2

is "programs hear that Vein draws Sixel" "$(answer '\e[c' c)" "$'\\E[?62;4;22'"
is "and Kitty pictures" "$(answer '\e_Gi=31,s=1,v=1,a=q,f=24;AAAA\e\\\\' K)" "$'\\E_Gi=31;O'"
is "and not that they run in another terminal" "$(ask 'echo $TERM_PROGRAM$KITTY_WINDOW_ID$VTE_VERSION')" vein

show raw;    is "a raw picture" "$(pixel 23 20)$(pixel 213 108)$(pixel 223 58)" ff0000ff0000$ground
show png;    is "a PNG" "$(pixel 100 50)" 00ff00
show sixel;  is "a Sixel picture" "$(pixel 100 50)" ffff00
show behind; is "text on top of a picture" "$(pixel 100 50)$(pixel 28 26)" 0000ffd6dfd9; shot behind
show moving; seen=$(for i in 1 2 3 4 5 6 7 8; do pixel 100 50; echo; sleep 0.13; done | sort -u | tr '\n' ' ')
is "a moving picture" "$seen" "ffff00 ffffff "

show "raw png raw png raw png raw"
# Which one is cut at the top depends on the height of a line.
top=$(pixel 108 18); is "a picture that is partly scrolled away" "${top/00ff00/ff0000}$(pixel 100 500)" ff0000ff0000; shot scrolled
run "less $work/shell"; is "less covers pictures" "$(pixel 100 300)" $ground
key q; sleep 0.2; is "and they come back after it" "$(pixel 100 400)" 00ff00
run clear; is "clear removes them" "$(pixel 100 100)" $ground

show "photo photo" 1.5
is "two photos of 12 megapixels" "$(pixel 100 100)$(pixel 100 400)" 0000ff0000ff; shot photos
show many 0.5; shot many
key ctrl+shift+d; show many 0.5; key ctrl+shift+e; show raw; shot panes
is "two panes full of pictures leave room for a third" "$(pixel 500 350)" ff0000
is "and still show themselves" "$(pixel 23 20)$(pixel 468 20)" ff0000ff0000
key ctrl+shift+t; show many 0.5; shot tab; is "and for the next tab" "$(pixel 23 20)$(pixel 23 40)" ff0000ff3c00
key ctrl+Tab; sleep 0.3; is "pictures come back with their tab" "$(pixel 23 20)$(pixel 468 20)$(pixel 500 350)" ff0000ff0000ff0000
key ctrl+shift+w; key ctrl+shift+w; key ctrl+shift+w; is "closing panes leaves the others alone" "$(pixel 23 20)" ff0000
kill $app; wait $app 2>/dev/null
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
