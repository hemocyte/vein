#!/bin/bash
# Bold and italic with several fonts, also for someone who chose no font. Run it like tabs.sh.
# tools/bench/get-sway.sh gets the fonts.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/fonts; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
all=${VEIN_TOOLS:-$HOME/.cache/vein-tools}/sway/usr/share/fonts/truetype
export FONTCONFIG_FILE=$work/fonts.conf XDG_CONFIG_HOME=$work/conf SHELL=$work/shell; mkdir -p "$XDG_CONFIG_HOME/vein"
source "$root/tools/ui-test/lib.sh"
mkdir "$work/plain"; cp "$all/jetbrains-mono/JetBrainsMono-Regular.ttf" "$work/plain"

# start NAME MONOSPACE CHOSEN FOLDER...   opens Vein with only the fonts in these folders. MONOSPACE is the
# monospaced font of the system, CHOSEN the one in the settings. Keeps a picture of each style.
start() {
  local name=$1 mono=$2 chosen=$3; shift 3
  { echo '<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd"><fontconfig>'
    printf '<dir>%s</dir>' "$@"
    # Ubuntu has a file that makes the missing bold and italic faces up. It has to change nothing.
    echo '<include ignore_missing="yes">/etc/fonts/conf.d/90-synthetic.conf</include>'
    printf '<cachedir>%s/cache</cachedir><match target="pattern"><test name="family"><string>monospace</string></test>' "$work"
    printf '<edit name="family" mode="prepend" binding="strong"><string>%s</string></edit></match></fontconfig>' "$mono"; } > "$FONTCONFIG_FILE"
  { [ -z "$chosen" ] || echo "font = \"$chosen\""; echo 'font_size = 20'; } > "$XDG_CONFIG_HOME/vein/config.toml"
  "$vein" 2>> "$out/errors" & app=$!; sleep 1.2
  run "stty size > size"; rows=$(cut -d' ' -f1 size); high=$((568 / rows))
  run "clear; tput civis; printf 'magnify\n\e[1mmagnify\n\e[0;3mmagnify\n\e[0;1;3mmagnify\e[0m\n\n'"; shot "$name"
  for i in 0 1 2 3; do grim -t ppm -g "18,$((16 + high * i)) 110x$high" "$out/$name-$i.ppm"; done
  kill $app; wait $app 2>/dev/null
}
# How many different pictures there are of the four styles, and whether the bold ones have more ink.
styles() {
  python3 - "$out/$1" <<'END'
import sys
pages = [open(f"{sys.argv[1]}-{i}.ppm", "rb").read()[15:] for i in range(4)]
ink = [sum(abs(b - p[0]) for b in p) for p in pages]
print(len(set(pages)), "bold" if ink[1] > ink[0] * 1.1 and ink[3] > ink[2] * 1.1 else "not bold")
END
}
same() { cmp -s "$out/$1-$3.ppm" "$out/$2-$3.ppm" && echo same || echo different; }

start dejavu "DejaVu Sans Mono" "" "$all/dejavu"
is "the font of the system has four styles" "$(styles dejavu)" "4 bold"
start ubuntu "Ubuntu Sans Mono" "" "$all/ubuntu"
is "also when one file has all weights" "$(styles ubuntu)" "4 bold"
start without "JetBrains Mono" "" "$work/plain" "$all/dejavu"
is "a font of the system without bold gives way" "$(styles without) $(same without dejavu 0)" "4 bold same"
start chosen "DejaVu Sans Mono" "JetBrains Mono" "$all/dejavu" "$all/jetbrains-mono"
is "a font from the settings has four styles" "$(styles chosen) $(same chosen dejavu 0)" "4 bold different"
start alone "DejaVu Sans Mono" "jetbrains mono" "$work/plain" "$all/dejavu"
# Rows start at a part of a pixel, so the pictures differ although the letters don't.
is "one without bold stays when it was chosen" "$(styles alone | cut -d' ' -f2-) $(same alone chosen 0)" "not bold same"
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
