#!/bin/bash
# Changes the theme while Vein runs and reads colours off the screen. Run it like tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/themes; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
source "$root/tools/ui-test/lib.sh"
export XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$(dirname "$conf")"
save() { printf '%b' "$1" > "$conf"; sleep 1.5; }
pixel() { grim -g "$1,$2 1x1" -t ppm - | tail -c 3 | od -An -tx1 | tr -d ' \n'; }
SHELL=$work/shell "$vein" 2>> "$out/errors" & app=$!; sleep 1

is "the default background" "$(pixel 700 500)" 161618
# A line of red cells, and one row further down nothing.
run "clear; printf '\e[41m%80s\e[0m\n' ''"
save 'theme = "nord"\n'
is "a theme changes the background" "$(pixel 700 500)" 2e3440
is "up to the edge of the window" "$(pixel 0 599)$(pixel 899 0)" 2e34402e3440
is "coloured cells lie on top of it" "$(pixel 300 18)" bf616a
shot nord
key ctrl+shift+d; run "printf '\e]11;#204060\e\\\\\\\\'"
is "a program changes its own pane" "$(pixel 700 500)" 204060
is "and not the one beside it" "$(pixel 200 500)" 2e3440
run "printf '\e]111\e\\\\\\\\\e[?5h'"
is "a reversed screen shows the text colour" "$(pixel 700 500)" d8dee9
run "printf '\e[?5l'"
key ctrl+shift+t; save 'theme = "solarized-light"\n'; run "ls --color=always /"; shot light
is "a light theme" "$(pixel 700 500)" fdf6e3
key ctrl+Tab; is "in every tab" "$(pixel 200 500)" fdf6e3; shot light-split
save 'theme = "light"\n[colors]\nbackground = "#102030"\nred = "#00ff00"\n'
is "an own background" "$(pixel 200 500)" 102030
key ctrl+shift+s; is "the sidebar follows the theme" "$(pixel 100 500)" 152534; key ctrl+shift+s
is "an own colour" "$(pixel 300 18)" 00ff00
save 'theme = "nope"\n'; shot unknown
is "an unknown theme changes nothing" "$(pixel 200 500)" 102030
rm "$conf"; sleep 1.5; is "the default is back" "$(pixel 200 500)" 161618
kill $app; wait $app 2>/dev/null
echo 'theme = "gruvbox-light"' > "$conf"; SHELL=$work/shell "$vein" 2>> "$out/errors" & app=$!; sleep 1
is "a theme from the start" "$(pixel 700 500)" fbf1c7
kill $app; wait $app 2>/dev/null
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
