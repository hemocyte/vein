#!/bin/bash
# Shows and hides the sidebar, pins tabs, and starts Vein again to see what comes back. Run it like
# tabs.sh.
source "$(dirname "$0")/lib.sh"
mkdir -p "$work/one/.git" "$work/two" "$work/six"
echo "ref: refs/heads/topic" > "$work/one/.git/HEAD"
export HOME=$work XDG_STATE_HOME=$work/state; file=$XDG_STATE_HOME/vein/tabs.json
# What the file says, as NAME:FOLDER,FOLDER for every tab.
saved() { python3 -c 'import json,sys
for t in json.load(open(sys.argv[1]))["tabs"]: print(t["name"] + ":" + ",".join(n["folder"].split("/")[-1] for n in t["nodes"] if not n["split"]), end=" ")' "$file" 2>&1; }
name() { run "printf '\e]2;$1\a'"; }
columns() { local s; s=$(ask "stty size"); echo "${s#* }"; }

# The first start ever. Every other test begins with a hidden sidebar.
open; shot first-start; narrow=$(columns)
is "no file before it is needed" "$(ls "$XDG_STATE_HOME" 2>/dev/null)" ""
key ctrl+shift+s; whole=$(columns)
is "the first start shows the sidebar, which takes room from the panes" "$([ "$narrow" -lt $((whole - 20)) ] && echo yes)" yes
quit; open; is "a hidden one stays hidden" "$(columns)" "$whole"
key ctrl+shift+s; is "until it is shown again" "$(columns)" "$narrow"
quit; open; is "and then that is kept" "$(columns)" "$narrow"
echo '{"tabs": []}' > "$file"; quit; open; is "a file that doesn't say shows it" "$(columns)" "$narrow"
key ctrl+shift+s
d hold ctrl+shift+s; sleep 0.2; is "holding the shortcut switches it once" "$(columns)" "$narrow"

name one; first=$(ask tty)
key ctrl+shift+n; run "cd one"; name two; second=$(ask tty); key ctrl+shift+d; run "cd ../two"; name right
key ctrl+shift+n; run "cd ../six"; name three; third=$(ask tty); sleep 1.2; shot three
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
place() { d move 500 300; sleep 0.2; grim -g "20,$(($1 * 48 - 15 + lower)) 150x16" -t ppm - | md5sum; }
key alt+1; run "cd ../six"; run "cd ../one"; key alt+3; run "cd one"; sleep 1.3; same=$(place 1)
run "echo 'ref: refs/heads/other' > .git/HEAD"; sleep 1.3; shot checkout
differs "a checkout in one tab shows in the other" "$(place 1)" "$same"
run "cd .."; key alt+2; sleep 0.3

row 1; run "cd ../six"; sleep 1.3; is "a new folder is saved" "$(saved)" "two:six,two three:six "
run "cd ../one"; sleep 1.3
run "sleep 1; echo hello"; row 3; before=$(pixel 205 $((40 + lower))); sleep 1.2
differs "new output leaves a mark" "$(pixel 205 $((40 + lower)))" "$before"; shot mark
row 1; row 3; is "which goes when the tab was seen" "$(pixel 205 $((40 + lower)))" "$before"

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
pin 1; key ctrl+shift+n; cross 1; is "the cross closes a pinned tab too" "$(saved)$(shells)" 1

run "cd six"; name kept; key ctrl+shift+p; sleep 1.2; run exit; sleep 0.4
is "leaving the last shell closes the window" "$(kill -0 $app 2>/dev/null && echo open || echo closed)" closed
is "with the pin kept" "$(saved)" "kept:six "

open; one=$app; key ctrl+shift+n; name first; open; two=$app; name second; key ctrl+shift+p; sleep 0.3
swaymsg -q '[pid='$one'] focus'; app=$one; key ctrl+shift+p; sleep 0.3
is "two windows keep each other's pins" "$(saved | tr ' ' '\n' | cut -d: -f1 | tr '\n' ' ')" "kept second first "
key alt+1; key ctrl+shift+w; swaymsg -q '[pid='$two'] focus'; app=$two; run "cd two"; sleep 1.3
is "a tab that one closed does not come back" "$(saved | tr ' ' '\n' | cut -d: -f1 | tr '\n' ' ')" "second first "
key ctrl+shift+n; flock "$file.lock" sh -c "touch $work/locked; sleep 2" & while [ ! -e "$work/locked" ]; do sleep 0.02; done
key ctrl+shift+p; held=$(saved | wc -w); sleep 2.2
is "a window waits while another one saves" "$held $(saved | wc -w)" "2 3"
kill $one $two; wait $one $two 2>/dev/null

python3 -c 'import json,sys
node = lambda f: {"split": "", "share": 0, "folder": f}
json.dump({"sidebar": True, "tabs": [{"pin": str(i), "name": "tab %d" % i, "focused": 0, "nodes": [node(sys.argv[2] + ("/shut" if i == 1 else "/two") if i else "/no/such/folder")]} for i in range(20)]}, open(sys.argv[1], "w"))' "$file" "$work"
mkdir -m 0 shut
open; is "twenty pinned tabs" "$(shells) $(saved | wc -w)" "1 40"; shot many
row 5; is "the list is scrolled to the new tab" "$(ask pwd)" "$work/two"
press 90 570; is "whose row is the last one" "$(ask pwd)" "$work"
d move 90 100; d scroll -100; sleep 0.2; row 1; shot gone
is "a folder that is gone becomes the home folder" "$(ask pwd)" "$work"
key ctrl+shift+d; sleep 0.3; is "but stays the saved one, also after a split" "$(saved | grep -o ":folder[^ ]*")" ":folder,$(basename "$work")"
share() { python3 -c 'import json,sys; print([n["share"] for n in json.load(open(sys.argv[1]))["tabs"][0]["nodes"] if n["split"]])' "$file"; }
half=$(share); drag 560 300 660 300; sleep 0.3; differs "a divider that was dragged is saved" "$(share)" "$half"
bar() { part "8,574 500x24"; }; first=$(ask tty); sleep 5; before=$(bar); row 2; is "a folder that can't be entered becomes it too" "$(ask pwd)" "$work"; differs "in a shell of its own" "$(ask tty)" "$first"; differs "with a message" "$(bar)" "$before"; shot shut
quit

rm "$file"; open; name late; flock "$file.lock" sh -c "touch $work/locked2; sleep 0.35" & while [ ! -e locked2 ]; do sleep 0.02; done
d key ctrl+shift+p; quit; is "a window that closes waits for another one that saves" "$(saved)" "late:$(basename "$work") "
mv "$file" real.json; ln -s "$work/real.json" "$file"; open; name linked; key ctrl+shift+p; sleep 0.3; quit
is "a file behind a link stays there" "$([ -L "$file" ] && echo link) $(saved | wc -w)" "link 2"; rm "$file"
echo '{"sidebar": true, "tabs": [{"pin": "a", "name": "odd", "focused": 0, "nodes": []}]}' > "$file"
open; key ctrl+shift+p; sleep 0.3; quit; is "a tab that Vein can't read stays in the file" "$(grep -c '"odd"' "$file") $(saved | wc -w)" "1 2"

echo '{"sidebar": true, "tabs": [{' > "$file"; open; shot damaged
is "a damaged file is kept" "$(cat "$file.damaged")" '{"sidebar": true, "tabs": [{'
is "and Vein starts without pins" "$(shells) $(ask pwd)" "1 $work"
key ctrl+shift+p; sleep 0.3; is "which can be made again" "$(saved | wc -w)" 1; quit
echo "again" > "$file"; open; quit; is "and a second one takes no place" "$(cat "$file.damaged-2") $(head -c 5 "$file.damaged")" 'again {"sid'
rm -r "$XDG_STATE_HOME"; mkdir -p "$XDG_STATE_HOME/vein"; chmod 500 "$XDG_STATE_HOME/vein"
open; before=$(bar); key ctrl+shift+p; differs "a folder that can't be written gives a message" "$(bar)" "$before"; is "and does no harm" "$(ask pwd)" "$work"; shot readonly; quit
chmod 700 "$XDG_STATE_HOME/vein"
finish
