#!/bin/bash
# Checks what does and does not close the window. Run it like tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}"); failed=0
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"; export SHELL=$work/shell
opened() { for _ in $(seq 200); do swaymsg -t get_tree | grep -q "\"pid\": $app," && break; sleep 0.05; done; sleep 0.8; }
# try NAME open|closed COMMAND...   "close" is the close button of the desktop, the rest goes to drive
try() {
  local name=$1 want=$2 app got state; shift 2
  # Every window starts without pinned tabs and with a hidden sidebar.
  state=$(mktemp -d "$XDG_RUNTIME_DIR/state.XXX"); mkdir "$state/vein"; echo '{"sidebar": false}' > "$state/vein/tabs.json"
  XDG_STATE_HOME=$state "$vein" & app=$!; opened
  { for c in "$@"; do [ "$c" = close ] && { sleep 0.5; swaymsg -q '[title=".*"] kill'; } || echo "$c"; done; sleep 0.3; } | "$root/build/window/drive" > /dev/null
  sleep 0.3; got=$(kill -0 $app 2>/dev/null && echo open || echo closed)
  if [ "$got" = "$want" ]; then echo "ok    $name"; else echo "FAIL  $name: $got"; failed=1; fi
  kill $app 2>/dev/null; wait $app 2>/dev/null
}
try "Ctrl+Q as the very first key" open "key ctrl+q"
try "Ctrl+Q after a new tab" open "key ctrl+shift+n" "sleep 200" "key ctrl+q"
try "Ctrl+Shift+Q" closed "key ctrl+shift+q"
try "close button" closed close
try "close button after Ctrl+C" closed "key ctrl+c" "sleep 100" close
try "close button after Ctrl+Tab" closed "key ctrl+shift+n" "sleep 200" "key ctrl+Tab" "sleep 100" close
# Now with a program running in the shell. Vein asks once, and closing again is the answer.
busy=("type sleep 100" "key Return" "sleep 300")
try "a program keeps the window open" open "${busy[@]}" close
try "until the close button comes again" closed "${busy[@]}" close "sleep 700" close
try "Ctrl+Shift+Q asks too" open "${busy[@]}" "key ctrl+shift+q"
try "and closes the second time" closed "${busy[@]}" "key ctrl+shift+q" "sleep 600" "key ctrl+shift+q"
try "twice at once is no answer" open "${busy[@]}" "key ctrl+shift+q" "key ctrl+shift+q"
try "nor is a late one" open "${busy[@]}" "key ctrl+shift+q" "sleep 5200" "key ctrl+shift+q"
try "nor is holding the key" open "${busy[@]}" "hold ctrl+shift+w"
try "nor is holding Ctrl+Shift+Q" open "${busy[@]}" "hold ctrl+shift+q"
try "closing the pane" closed "${busy[@]}" "key ctrl+shift+w" "sleep 600" "key ctrl+shift+w"
cross=("move 205 48" "down" "up")
try "the cross of the tab asks" open "${busy[@]}" "key ctrl+shift+s" "sleep 200" "${cross[@]}"
try "and closes" closed "${busy[@]}" "key ctrl+shift+s" "sleep 200" "${cross[@]}" "sleep 600" "${cross[@]}"
try "the cross asks for a program in another pane too" open "${busy[@]}" "key ctrl+shift+d" "sleep 300" "key ctrl+shift+s" "sleep 200" "${cross[@]}"
try "another tab counts for the window" open "${busy[@]}" "key ctrl+shift+n" "sleep 300" "key ctrl+shift+q"
try "but not for a pane without a program" closed "${busy[@]}" "key ctrl+shift+n" "sleep 300" "key ctrl+shift+w" "key ctrl+c" "sleep 200" "key ctrl+shift+q"
try "a program that ended is no reason" closed "type sleep 0.1" "key Return" "sleep 500" "key ctrl+shift+q"
try "a program in the background neither" closed "type sleep 100 &" "key Return" "sleep 300" "key ctrl+shift+q"
# The desktop can go away without asking, and nobody can answer a question then. Only the last try can do this.
"$vein" & app=$!; opened; { for c in "${busy[@]}"; do echo "$c"; done; sleep 0.3; } | "$root/build/window/drive" > /dev/null
kill "$(pgrep -x -P "$PPID" sway)"; for _ in $(seq 30); do kill -0 $app 2>/dev/null || break; sleep 0.1; done
if kill -0 $app 2>/dev/null; then echo "FAIL  the desktop goes away: still there"; kill $app; failed=1; else echo "ok    the desktop goes away"; fi
exit $failed
