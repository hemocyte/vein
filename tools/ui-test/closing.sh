#!/bin/bash
# Checks what does and does not close the window. Run it like tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}"); failed=0
# try NAME open|closed COMMAND...   "close" is the close button of the desktop, the rest goes to drive
try() {
  local name=$1 want=$2 app got; shift 2
  "$vein" & app=$!; sleep 0.8
  { for c in "$@"; do [ "$c" = close ] && { sleep 0.5; swaymsg -q '[title=".*"] kill'; } || echo "$c"; done; sleep 0.3; } | "$root/build/ui-test/drive" > /dev/null
  sleep 0.3; got=$(kill -0 $app 2>/dev/null && echo open || echo closed)
  if [ "$got" = "$want" ]; then echo "ok    $name"; else echo "FAIL  $name: $got"; failed=1; fi
  kill $app 2>/dev/null; wait $app 2>/dev/null
}
try "Ctrl+Q as the very first key" open "key ctrl+q"
try "Ctrl+Q after a new tab" open "key ctrl+shift+t" "sleep 200" "key ctrl+q"
try "Ctrl+Shift+Q" closed "key ctrl+shift+q"
try "close button" closed close
try "close button after Ctrl+C" closed "key ctrl+c" "sleep 100" close
try "close button after Ctrl+Tab" closed "key ctrl+shift+t" "sleep 200" "key ctrl+Tab" "sleep 100" close
exit $failed
