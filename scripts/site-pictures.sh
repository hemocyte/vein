#!/bin/bash
# Takes the pictures of Vein for the documentation, into docs/site. Look at them before you commit them.
# Usage: scripts/site-pictures.sh [PROGRAM]
#
# Everything in them is invented, in a home folder of its own. The engine's version is the real one.
if [ "${1:-}" != --inside ]; then
  set -euo pipefail
  root=$(cd "$(dirname "$0")/.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
  "$root/scripts/lib/build-driver.sh"
  export VEIN_OWN_BUTTONS=1   # GNOME draws no title bar for Vein, so most people see these
  exec "$root/scripts/compositor.sh" "$0" --inside "$vein"
fi
shift
source "$(dirname "$0")/../tests/window/lib.sh"
# Twice as many pixels, for sharp text on every screen.
screen() { swaymsg -q -- output HEADLESS-1 mode --custom "$(($1 * 2))x$(($2 * 2))@60Hz" scale 2; }
to=$root/docs/site/pictures; mkdir -p "$to"
export HOME=$work/home XDG_CONFIG_HOME=$work/conf XDG_STATE_HOME=$work/state
export GIT_AUTHOR_NAME=Ada GIT_AUTHOR_EMAIL=ada@example.com GIT_CONFIG_NOSYSTEM=1
export GIT_COMMITTER_NAME=$GIT_AUTHOR_NAME GIT_COMMITTER_EMAIL=$GIT_AUTHOR_EMAIL GIT_PAGER=cat
conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$HOME" "$(dirname "$conf")"
save() { printf 'cursor_blink = false\n%b' "$1" > "$conf"; sleep 1.5; }
picture() { d move 1919 1079; sleep "${2:-1.3}"; grim -l 9 "$to/$1.png"; }

# The projects.
project() { mkdir -p "$HOME/$1"; cd "$HOME/$1" || exit 2; git init -q -b "$2"; }
commit() { git add -A; git commit -q --allow-empty -m "$1"; }
project harbor main
mkdir -p src test; echo '{ "name": "harbor", "type": "module" }' > package.json
cat > src/tide.js <<'JS'
// High water at a place, in metres.
export function highWater(place, day) {
  const range = place.range;
  return place.mean + range / 2;
}
JS
cat > test/tide.test.js <<'JS'
import { test } from "node:test";
import assert from "node:assert/strict";
import { highWater, isSpring } from "../src/tide.js";

const quay = { mean: 0.9, range: 1.5 };
test("a spring tide is higher", () => assert.ok(highWater(quay, 0) > 1.65));
test("a neap tide is lower", () => assert.ok(highWater(quay, 7) < 1.65));
test("a full moon counts too", () => assert.ok(isSpring(15)));
JS
commit "Read the tide tables"
git switch -q -c spring-tides; commit "Draw the ships at the quay"; commit "Show the wind too"
cat > src/tide.js <<'JS'
// The sun and the moon pull together.
export function isSpring(day) {
  const turn = (2 * Math.PI * day) / 29.53;
  return Math.abs(Math.cos(turn)) > 0.9;
}

// High water at a place, in metres.
export function highWater(place, day) {
  const range = place.range * strength(day);
  return place.mean + range / 2;
}

const strength = d => isSpring(d) ? 1.2 : 0.9;
JS
project lighthouse main; echo 'module lighthouse' > go.mod; commit "Turn the lamp"
project notes main; echo '- Ask the harbour master about the new buoys' > todo.md; commit "Notes"
cd "$HOME" || exit 2

# A prompt with the folder, and nothing of the user's own settings.
cat > "$work/rc" <<'RC'
PS1='\[\e[32m\]\w\[\e[0m\] \[\e[1m\]$\[\e[0m\] '
alias ls='ls --color=always'
sample() {
  clear; git log --oneline -3
  git diff --color=always -U0 | grep --color=never range
  for bright in 3 9; do for i in 0 1 2 3 4 5 6 7; do printf '\e[%s%sm████\e[0m ' $bright $i; done; echo; done
  ls
}
RC
printf '#!/bin/bash\n[ $# -eq 0 ] || exec /bin/bash "$@"\nexec /bin/bash --rcfile %s -i\n' "$work/rc" > "$work/shell"
name() { key ctrl+shift+r; d type "$1"; key Return; }

screen 1040 540; save ''; open
run "cd ~/harbor; clear"; name harbor; key ctrl+shift+p
key ctrl+shift+t; run "cd ~/lighthouse; clear"; name lighthouse; key ctrl+shift+p
key ctrl+shift+t; run "cd ~/notes; clear"; name notes
key ctrl+shift+t; run "cd ~; clear"; name ferry; run "sleep 3; echo The ferry is in"
key alt+1; run "git diff"
key ctrl+shift+d; run "clear; node --test"; sleep 1
key ctrl+shift+e; run "clear; git log --oneline"
sleep 1; key ctrl+shift+Left
picture window
grim -l 9 -g "0,0 420x250" "$to/sidebar.png"

# One pane in each theme.
key ctrl+shift+t; key ctrl+shift+s; run "cd ~/harbor; clear"
screen 440 234; run sample
for theme in $(sed -n 's/^# \(moss, .*\)/\1/p; s/^# \(solarized-dark, .*\)\.$/\1/p' "$root/docs/config.toml" | tr -d ',' | sed 's/ or / /'); do
  save "theme = \"$theme\"\n"; picture "theme-$theme" 0.3
done
quit
finish
