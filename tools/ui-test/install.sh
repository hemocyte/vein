#!/bin/bash
# Installs Vein in an empty home folder, starts it as the desktop does, and removes it again. Run it like
# tabs.sh. Needs jq.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/install; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
source "$root/tools/ui-test/lib.sh"
export HOME="$work/my home"; mkdir "$HOME"; unset XDG_DATA_HOME XDG_CONFIG_HOME XDG_STATE_HOME
entry=$HOME/.local/share/applications/vein.desktop
# What the desktop gives a program: no terminal variables, and a short PATH.
desktop() { env -i HOME="$HOME" PATH=/usr/bin:/bin XDG_RUNTIME_DIR="$XDG_RUNTIME_DIR" WAYLAND_DISPLAY="$WAYLAND_DISPLAY" SHELL=/bin/bash "$@"; }
windows() { swaymsg -t get_tree | jq -r '.. | objects | select(.app_id?) | .app_id' | sort | uniq -c | tr -s ' '; }

"$root/tools/install.sh" "$vein" > "$out/says" 2>&1; is "it installs" "$? $(head -1 "$out/says" | cut -d' ' -f1)" "0 Installed"
is "the program is a copy" "$(cmp "$vein" "$HOME/.local/bin/vein" && [ ! -L "$HOME/.local/bin/vein" ] && echo yes)" yes
if command -v desktop-file-validate > /dev/null; then is "the menu entry is valid" "$(desktop-file-validate "$entry" 2>&1)" ""; fi
is "the icon is there" "$(find "$HOME/.local/share/icons" -name vein.svg | wc -l)" 1
# The desktop itself runs in the home folder.
(cd "$HOME" && desktop gio launch "$entry") & sleep 1.5
is "the desktop can start it, and knows the window by its name" "$(windows)" " 1 vein"
run "pwd > $work/a"; is "it starts in the home folder" "$(cat "$work/a")" "$HOME"
"$root/tools/install.sh" "$vein" > /dev/null; run "echo on > $work/a"; is "installing again leaves the open one alone" "$(cat "$work/a")" on
is "and leaves no half files" "$(find "$HOME/.local" -name '*.??????' | grep -v desktop | wc -l)" 0
mkdir -p "$HOME/.config/vein"; echo 'font_size = 14' > "$HOME/.config/vein/config.toml"; key ctrl+shift+p; sleep 0.3
key ctrl+shift+q; sleep 0.3; is "it closes" "$(windows)" ""
"$root/tools/install.sh" --remove > /dev/null
is "removing leaves the settings and the pins" "$(cd "$HOME"; find .local .config -type f ! -name '*.lock' | sort | tr '\n' ' ')" ".config/vein/config.toml .local/state/vein/tabs.json "
exec {DRIVE[1]}>&-
exit $failed
