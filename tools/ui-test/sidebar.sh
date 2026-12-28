#!/bin/bash
# Shows and hides the sidebar, pins tabs, and starts Vein again to see what comes back. Run it like
# tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/sidebar; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); mkdir -p "$work/one/.git" "$work/two" "$work/six"; cd "$work" || exit 2
echo "ref: refs/heads/topic" > "$work/one/.git/HEAD"
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
source "$root/tools/ui-test/lib.sh"
export HOME=$work XDG_STATE_HOME=$work/state SHELL=$work/shell; file=$XDG_STATE_HOME/vein/tabs.json
pixel() { grim -g "$1,$2 1x1" -t ppm - | tail -c 3 | od -An -tx1 | tr -d ' \n'; }
open() { "$vein" 2>> "$out/errors" & app=$!; sleep 1; }
quit() { key ctrl+shift+q; wait $app 2>/dev/null; }
# What the file says, as NAME:FOLDER,FOLDER for every tab.
saved() { python3 -c 'import json,sys
for t in json.load(open(sys.argv[1]))["tabs"]: print(t["name"] + ":" + ",".join(n["folder"].split("/")[-1] for n in t["nodes"] if not n["split"]), end=" ")' "$file" 2>&1; }
name() { run "printf '\e]2;$1\a'"; }
row() { press 90 $(($1 * 42 - 20)); }
pin() { press 187 $(($1 * 42 - 20)); }
cross() { press 209 $(($1 * 42 - 20)); }
columns() { local s; s=$(ask "stty size"); echo "${s#* }"; }

open; whole=$(columns)
is "no file before it is needed" "$(ls "$XDG_STATE_HOME" 2>/dev/null)" ""
key ctrl+shift+s; narrow=$(columns)
is "the sidebar takes room from the panes" "$([ "$narrow" -lt $((whole - 20)) ] && echo yes)" yes
key ctrl+shift+s; is "and gives it back" "$(columns)" "$whole"
d hold ctrl+shift+s; sleep 0.2; is "holding the shortcut switches it once" "$(columns)" "$narrow"

name one; first=$(ask tty)
key ctrl+shift+t; run "cd one"; name two; second=$(ask tty); key ctrl+shift+d; run "cd ../two"; name right
key ctrl+shift+t; run "cd ../six"; name three; third=$(ask tty); sleep 1.2; shot three
row 1; is "a click on a row" "$(ask tty)" "$first"
row 3; is "a click on the last row" "$(ask tty)" "$third"
row 2; key ctrl+shift+Left; is "a click on the row between them" "$(ask tty)" "$second"
key ctrl+shift+p; sleep 1.2
is "a pinned tab is saved with its splits" "$(saved)" "two:one,two "
key alt+3; key alt+1; is "and becomes the first" "$(ask tty)" "$second"
row 3; pin 3; is "a click on the pin of another tab" "$(saved)" "two:one,two three:six "
is "goes after the first pinned one" "$(key alt+2; ask tty)" "$third"
shot pinned
# The second line of a row, as a picture to compare. The pointer must not be on the row.
place() { d move 500 300; sleep 0.2; grim -g "32,$(($1 * 42 - 20)) 150x16" -t ppm - | md5sum; }
key alt+1; run "cd ../six"; run "cd ../one"; key alt+3; run "cd one"; sleep 1.3; same=$(place 1)
run "echo 'ref: refs/heads/other' > .git/HEAD"; sleep 1.3; shot checkout
differs "a checkout in one tab shows in the other" "$(place 1)" "$same"
run "cd .."; key alt+2; sleep 0.3

row 1; run "cd ../six"; sleep 1.3; is "a new folder is saved" "$(saved)" "two:six,two three:six "
run "cd ../one"; sleep 1.3
run "sleep 1; echo hello"; row 3; before=$(pixel 207 12); sleep 1.2
differs "new output leaves a mark" "$(pixel 207 12)" "$before"; shot mark
row 1; row 3; is "which goes when the tab was seen" "$(pixel 207 12)" "$before"

key alt+1; run "cd ../one"; sleep 1.3; key alt+3; sleep 0.3
kill -9 $app; wait $app 2>/dev/null; open; sleep 0.3; shot asleep; grey=$(place 1)
echo "ref: refs/heads/topic" > "$work/one/.git/HEAD"; key ctrl+shift+s; key ctrl+shift+s; sleep 0.3
differs "a sleeping tab shows its branch" "$(place 1)" "$grey"
is "after a kill only one shell starts" "$(shells)" 1
is "the sidebar is still open" "$(columns)" "$narrow"
is "the folder is the one Vein was started in" "$(ask pwd)" "$work"
row 1; sleep 0.3; is "a click starts the shells of a pinned tab" "$(shells)" 3
is "the focus is where it was" "$(ask pwd)" "$work/one"
key ctrl+shift+Right; is "and the folder of the split" "$(ask pwd)" "$work/two"
key ctrl+Tab; is "Ctrl+Tab leaves out sleeping tabs" "$(ask pwd)" "$work"
is "a tab that sleeps stays asleep" "$(shells)" 3

row 1; run exit; run exit; sleep 0.3
is "exit in the last shell leaves the tab asleep" "$(shells) $(saved)" "1 two:one three:six "; shot exited
key alt+1; is "and its folder comes back" "$(ask pwd)" "$work/one"
key ctrl+shift+w; is "the shortcut closes the tab and its pin" "$(shells) $(saved)" "1 three:six "
pin 1; is "a sleeping tab goes with its pin" "$(saved)" ""
name four; pin 1; is "the pin can go in" "$(saved)" "four:$(basename "$work") "
pin 1; is "and out" "$(saved)$(shells)" 1
pin 1; key ctrl+shift+t; cross 1; is "the cross closes a pinned tab too" "$(saved)$(shells)" 1

run "cd six"; name kept; key ctrl+shift+p; sleep 1.2; run exit; sleep 0.4
is "leaving the last shell closes the window" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
is "with the pin kept" "$(saved)" "kept:six "

open; one=$app; key ctrl+shift+t; name first; open; two=$app; name second; key ctrl+shift+p; sleep 0.3
swaymsg -q '[pid='$one'] focus'; app=$one; key ctrl+shift+p; sleep 0.3
is "two windows keep each other's pins" "$(saved | tr ' ' '\n' | cut -d: -f1 | tr '\n' ' ')" "kept second first "
key alt+1; key ctrl+shift+w; swaymsg -q '[pid='$two'] focus'; app=$two; run "cd two"; sleep 1.3
is "a tab that one closed does not come back" "$(saved | tr ' ' '\n' | cut -d: -f1 | tr '\n' ' ')" "second first "
key ctrl+shift+t; flock "$file.lock" sh -c "touch $work/locked; sleep 2" & while [ ! -e "$work/locked" ]; do sleep 0.02; done
key ctrl+shift+p; held=$(saved | wc -w); sleep 2.2
is "a window waits while another one saves" "$held $(saved | wc -w)" "2 3"
kill $one $two; wait $one $two 2>/dev/null

python3 -c 'import json,sys
node = lambda f: {"split": "", "share": 0, "folder": f}
json.dump({"sidebar": True, "tabs": [{"pin": str(i), "name": "tab %d" % i, "focused": 0, "nodes": [node(sys.argv[2] if i else "/no/such/folder")]} for i in range(20)]}, open(sys.argv[1], "w"))' "$file" "$work/two"
open; is "twenty pinned tabs" "$(shells) $(saved | wc -w)" "1 40"; shot many
row 5; is "the list is scrolled to the new tab" "$(ask pwd)" "$work/two"
d move 90 100; d scroll -100; sleep 0.2; row 1; shot gone
is "a folder that is gone becomes the home folder" "$(ask pwd)" "$work"
quit

echo '{"sidebar": true, "tabs": [{' > "$file"; open; shot damaged
is "a damaged file is kept" "$(cat "$file.damaged")" '{"sidebar": true, "tabs": [{'
is "and Vein starts without pins" "$(shells) $(ask pwd)" "1 $work"
key ctrl+shift+p; sleep 0.3; is "which can be made again" "$(saved | wc -w)" 1; quit
rm -r "$XDG_STATE_HOME"; mkdir -p "$XDG_STATE_HOME/vein"; chmod 500 "$XDG_STATE_HOME/vein"
open; key ctrl+shift+p; is "a folder that can't be written does no harm" "$(ask pwd)" "$work"; shot readonly; quit
chmod 700 "$XDG_STATE_HOME/vein"
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
