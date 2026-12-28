#!/bin/bash
# Looks for old pixels that stay on the screen because Vein said that nothing changed there. After
# each step it takes a picture, makes the compositor redraw everything, and takes another. Both
# must be the same. Vein draws only the changed rows too, so its own picture can also have old pixels.
# That is why a second Vein does the same steps in a display of its own and draws every frame whole,
# with VEIN_DRAW_ALL=1. Its pictures must be the same as well.
# Run it like tabs.sh, with a seed as an optional second argument. Needs Python.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}"); seed=${2:-1}
out=$root/build/ui-test/changed-$seed${VEIN_DRAW_ALL:+-whole}; rm -rf "$out"; mkdir -p "$out"
if [ -z "${VEIN_DRAW_ALL:-}" ]; then
  VEIN_DRAW_ALL=1 "$root/tools/compositor.sh" "$0" "$vein" "$seed" > "$root/build/ui-test/changed-$seed.whole" 2>&1 & second=$!
fi
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
python3 "$root/tools/ui-test/images.py" "$work" || exit 2
source "$root/tools/ui-test/lib.sh"
export XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$(dirname "$conf")"
save() { printf '%b' "$1" > "$conf"; sleep 1.5; }
redraw() { swaymsg -q "[title=.*] opacity 0.99"; swaymsg -q "[title=.*] opacity 1"; sleep 0.06; }
bad=0; steps=0
same() {
  steps=$((steps + 1)); grim -t ppm "$work/seen.ppm"; redraw; grim -t ppm "$work/full.ppm"
  cmp -s "$work/seen.ppm" "$work/full.ppm" && return 0
  bad=$((bad + 1)); [ $bad -le 5 ] && cp "$work/seen.ppm" "$out/$steps-seen.ppm" && cp "$work/full.ppm" "$out/$steps-full.ppm"
  return 1
}
clean() { is "no old pixels: $1" "$(same && echo yes)" yes; note "$1"; }
# The picture can move on between the two pictures of one try. Old pixels would be there in every try.
clean_moving() { is "no old pixels: $1" "$(for i in 1 2 3 4 5 6; do same && echo yes && break; done)" yes; note "$1"; }
# The picture of this step, for the comparison with the Vein that draws every frame whole.
note() { echo "$(md5sum < "$work/full.ppm") $1" >> "$out/pictures"; [ -z "${VEIN_DRAW_ALL:-}" ] || cp "$work/full.ppm" "$out/last.ppm"; }
# A cursor that blinks would make the pictures of the two differ. It blinks at the end.
save 'cursor_blink = false\n'
WAYLAND_DEBUG=1 HOME=$work SHELL=$work/shell "$vein" 2> "$out/calls" & app=$!; sleep 1.2

redraw; clean "at the start"
key l; clean "typing"; key s; key Return; clean "a command"
printf '\e]2;go 🚀 now\a' > title; mkfifo "$work/pipe"; d type "python3 $root/tools/ui-test/noise.py $work/pipe $seed"; d key Return
exec 7> "$work/pipe"; sleep 0.5
for i in $(seq "${STEPS:-120}"); do echo >&7; sleep 0.05; same; note "random step $i"; done
is "no old pixels in $steps steps" $bad 0
exec 7>&-; sleep 0.3

# The bar that shows how far one scrolled fades out after a second. The two pictures must not catch it.
run "clear; ls --color=always -la /usr /usr/share"; clean "a list"
drag 100 100 400 300; clean "a selection"; press 600 500; clean "a selection that is gone"
d scroll -5; sleep 0.2; clean "scrolling back"; key x; sleep 1.2; clean "typing again"; key ctrl+u
run "clear; cat raw"; clean "a picture"; run "echo below"; clean "text below a picture"
printf '🙂 one\n🇩🇰 two\n🐿 three ✔ 中\n' > smile; run "clear; cat smile"; clean "emoji"; key l; clean "typing below emoji"; key ctrl+u
run "seq 60; cat smile"; clean "emoji that scrolled"; drag 100 500 300 560; clean "emoji selected"; press 600 300
run "cat moving"; clean_moving "a moving picture"; run clear; clean "no pictures"
run "mkdir -p proj/.git; touch proj/Cargo.toml; echo 'ref: refs/heads/one' > proj/.git/HEAD; cd proj"; sleep 1.3; clean "an engine and a branch"
run "echo 'ref: refs/heads/another' > .git/HEAD"; sleep 1.3; clean "another branch"; key l; clean "typing above them"; key ctrl+u; run "cd ..; clear"; sleep 1.3; clean "no engine and no branch"
key ctrl+shift+d; clean "a split"; key l; clean "typing in one pane"; key ctrl+u
key ctrl+shift+Left; clean "another focus"; drag 450 300 300 300; clean "a moved divider"
key ctrl+shift+Right; clean "the focus on the other side"; key ctrl+shift+e; clean "a split below"; drag 600 300 600 400; clean "a moved gap below"
key ctrl+shift+s; sleep 1.2; clean "the sidebar beside three panes"; key l; clean "typing in one of them"; key ctrl+u; key ctrl+shift+s; clean "three panes without it"
key ctrl+shift+w; clean "two panes again"; key ctrl+shift+Left
key ctrl+shift+t; clean "a new tab"; run "echo two"; clean "a command in it"
key ctrl+Tab; clean "the first tab"; key ctrl+shift+w; clean "a closed split"
# The folders in the sidebar are up to date after a second.
key ctrl+shift+s; sleep 1.2; clean "the sidebar"; run "printf '\e]2;first\a'"; sleep 1.2; clean "a new name in it"; key l; clean "typing beside it"; key ctrl+u
[ $lower = 0 ] || { d move 42 20; clean "the pointer on a button"; d move 60 20; clean "and on the next"; d move 500 300; clean "and gone"; }
d move $(at_row 2); clean "the pointer on a row"; d move $(at_pin 1); clean "the pointer on a pin"; key ctrl+shift+p; clean "a pinned tab"
run "cat ../title 2>/dev/null || cat title"; sleep 1.2; clean "an emoji in a name"
key ctrl+shift+r; clean "a field for a name"; d type "a name"; clean "a name in it"; key shift+Left; clean "a letter selected"; key Escape; clean "the old name"
key ctrl+shift+r; for i in $(seq 8); do d type "long name "; done; sleep 0.2; clean "a name that is too long"; key Return; clean "a new name"
run "sleep 0.8; echo done"; row 2; clean "another tab by mouse"; sleep 1.2; clean "a mark for new output"; row 1; clean "no mark"
run "mkdir -p deep/.git; echo 'ref: refs/heads/topic' > deep/.git/HEAD; cd deep"; sleep 1.2; clean "a folder and a branch"
run exit; sleep 0.3; clean "a tab that sleeps"; row 1; sleep 1.2; clean "a tab that woke up"
for i in $(seq 14); do key ctrl+shift+t; done; sleep 1.2; clean "a list that is too long"; key ctrl+shift+r; clean "naming the last tab"; key Escape; d move 90 300; d scroll -5; sleep 0.2; clean "the list scrolled"
for i in $(seq 14); do key ctrl+shift+w; done; sleep 0.3; clean "a short list"; d move 500 300; key ctrl+shift+s; clean "no sidebar"
save 'theme = "nord"\ncursor_blink = false\n'; clean "a theme"; key l; clean "typing after it"
save 'theme = "solarized-light"\nfont_size = 17\ncursor_blink = false\n'; clean "a light theme and another size"; key l; clean "typing after that"
key ctrl+plus; clean "larger text"; key ctrl+0; clean "the usual size"
d type "sleep 9"; d key Return; key ctrl+shift+w; clean "a question before closing"; key ctrl+c
save 'cursor_blink = false\nnonsense = 1\n'; clean "a message"; sleep 0.5; key l; clean "typing under a message"
save 'cursor_blink = false\n'; clean "no message"
# Nothing gets shown on another workspace. The shell goes on, and stops there or after the window is back.
hide() { d type "$1"; d key Return; swaymsg -q workspace 2; sleep "$2"; swaymsg -q workspace 1; sleep 0.3; }
hide "clear; sleep 0.5; seq 30; echo hidden" 1; clean "a window that was hidden"; key l; clean "typing after it was hidden"; key ctrl+u
hide "for i in 1 2 3 4 5 6 7 8 9; do sleep 0.1; echo \$i; done" 0.5; sleep 0.5; clean "a window that comes back halfway"
if [ $lower != 0 ]; then
  key ctrl+shift+s; key ctrl+shift+d; sleep 1.2; drag 898 598 798 498; clean "a corner dragged in"; key l; clean "typing after that"
  drag 798 498 848 568; clean "the corner dragged out"; key l; clean "typing after that too"; key ctrl+u; key ctrl+shift+w; key ctrl+shift+s
fi
swaymsg -q "[title=.*] resize set 700 500"; sleep 0.3; clean "a smaller window"; key l; clean "typing in it"
swaymsg -q "output HEADLESS-1 scale 2"; sleep 0.5; clean "a screen at 200%"; key l; clean "typing at 200%"; key Return; clean "a command at 200%"
# Large letters need more room than the glyph texture starts with. The first ones must still be there
# when it has grown.
save 'font_size = 72\ncursor_blink = false\n'
python3 -c 'for n, first in enumerate([65, 97, 48, 192, 224, 913, 1040]): open(f"letters{n}", "w").write("".join(chr(first + i) for i in range(20)))'
run "clear; cat letters0"; clean "large letters"; mv "$work/full.ppm" "$work/first.ppm"
for i in 1 2 3 4 5 6 0; do run "clear; cat letters$i"; done; clean "the same letters later"
is "large letters stay the same" "$(cmp -s "$work/first.ppm" "$work/full.ppm" && echo yes)" yes
save 'cursor_blink = false\n'
swaymsg -q "output HEADLESS-1 scale 1.5"; sleep 0.5; clean "a screen at 150%"; key l; clean "typing at 150%"; key Return; clean "a command at 150%"
swaymsg -q "output HEADLESS-1 scale 1"; sleep 0.5; clean "a screen at 100%"; key l; clean "typing at 100%"
save ''; key l; clean "a cursor that blinks"; sleep 0.6; clean "a cursor that blinked"

kill $app; wait $app 2>/dev/null
total=$(grep -c 'wl_surface.*attach(wl_buffer' "$out/calls"); whole=$(grep -cE 'wl_surface.*damage(_buffer)?\(0, 0, 2147483647, 2147483647\)' "$out/calls")
echo "      $whole of $total frames redrew the whole window"
is "most frames redraw only some rows" "$([ "$total" -gt 0 ] && [ $((whole * 2)) -lt "$total" ] && echo yes)" yes
exec {DRIVE[1]}>&-
if [ -n "${second:-}" ]; then
  wait $second; other=$out-whole/pictures
  # Moving pictures and the cursor are not at the same point in both.
  is "the same pictures as when every frame is drawn whole" "$(diff <(grep -v -e moving -e blink "$out/pictures") <(grep -v -e moving -e blink "$other") | grep '^[<>]' | cut -d' ' -f4- | sort -u | head -5)" ""
  is "all steps were compared" "$(wc -l < "$out/pictures")" "$(wc -l < "$other")"
fi
exit $failed
