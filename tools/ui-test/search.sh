#!/bin/bash
# Searches in what was printed. Run it like tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/search; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
source "$root/tools/ui-test/lib.sh"
export HOME=$work SHELL=$work/shell
"$vein" 2>> "$out/errors" & app=$!; sleep 1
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
is "the shell got none of it" "$(ask 'echo ok')" ok
run clear; printf 'one æble\ntwo\n' > list; run "cat list"; key ctrl+shift+d; run "clear; cat list"; left=$(text left 440)
key ctrl+shift+f; d type "two"; sleep 0.2; is "only the pane with the focus is searched" "$(text split 440)" "$left"; key Escape
key ctrl+shift+Left; key ctrl+shift+f; d type "two"; sleep 0.2; differs "and the other one after a change" "$(text other 440)" "$left"
key ctrl+shift+t; is "a new tab is not in a search" "$(ask 'echo new')" new
key alt+1; key Escape; is "and the first one goes on" "$(ask 'echo ok')" ok
key ctrl+shift+q; wait $app 2>/dev/null
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
