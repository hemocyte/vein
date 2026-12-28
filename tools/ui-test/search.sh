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
key ctrl+shift+f; d type needle7; sleep 0.2; first=$(text first); differs "it goes to what was found" "$first" "$end"
key Return; second=$(text second); differs "Enter goes to the next" "$second" "$first"
key shift+Return; is "Shift+Enter goes back" "$(text back)" "$first"
key Return; key Return; key Return; differs "a match further down" "$(text last)" "$second"
key Return; is "after the last comes the first" "$(text around)" "$first"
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
