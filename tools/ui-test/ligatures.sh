#!/bin/bash
# Compares JetBrains Mono with its twin without ligatures, JetBrains Mono NL. Run it like tabs.sh.
# tools/bench/get-sway.sh gets the font.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/ligatures; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
printf '<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd"><fontconfig><include>/etc/fonts/fonts.conf</include><dir>%s/sway/usr/share/fonts</dir><cachedir>%s/fonts</cachedir></fontconfig>' \
  "${VEIN_TOOLS:-$HOME/.cache/vein-tools}" "$work" > "$work/fonts.conf"
export FONTCONFIG_FILE=$work/fonts.conf XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$(dirname "$conf")"
source "$root/tools/ui-test/lib.sh"
cat > "$work/text" <<'END'
-> => != === >= <=
plain text 0123456789
\e[31m-\e[32m>\e[0m \e[31m!\e[32m=\e[0m
-> -> -> |
\e[1m-> != ===\e[0m
\e[3m-> != ===\e[0m
END

# Shows the text in font $1 and keeps a picture of every line as $2-LINE.
page() {
  printf 'font = "%s"\nfont_size = 16\n' "$1" > "$conf"; sleep 1.5
  size=$(ask "printf '\e[14t'; read -rs -d t -t 1 x; echo \"\${x#*;}\""); grid=$(ask "stty size")
  cw=$(awk -v p="${size#*;}" -v n="${grid#* }" 'BEGIN{print p/n}'); ch=$(awk -v p="${size%;*}" -v n="${grid% *}" 'BEGIN{print p/n}')
  run "clear; printf -- \"\$(cat $work/text)\\n\""; sleep 0.3; shot "$2"
  for n in 0 1 2 3 4 5; do line "$2-$n" "$n" 0 24; done
  line "$2-bar" 3 9 1
  # The cursor stands on the second half of the last !=.
  d type 'a != b'; key Left; key Left; key Left; line "$2-cursor" 6 0 24; key ctrl+c
}
# Keeps $4 cells of line $2 from column $3 on as $1.
line() {
  grim -t ppm -g "$(awk -v w="$cw" -v h="$ch" -v l="$2" -v c="$3" -v n="$4" 'BEGIN{printf "%d,%d %dx%d", 18+c*w, 16+l*h, n*w, h}')" "$out/$1.ppm"
}
sum() { md5sum < "$out/$1.ppm"; }

printf 'font = "JetBrains Mono"\nfont_size = 16\n' > "$conf"
SHELL=$work/shell "$vein" 2>> "$out/errors" & app=$!; sleep 1.2
page "JetBrains Mono" with; page "JetBrains Mono NL" without
differs "signs join" "$(sum with-0)" "$(sum without-0)"
differs "in bold" "$(sum with-4)" "$(sum without-4)"
differs "in italic" "$(sum with-5)" "$(sum without-5)"
is "other text is the same" "$(sum with-1)" "$(sum without-1)"
is "what follows stays in its column" "$(sum with-bar)" "$(sum without-bar)"
differs "and that column is not empty" "$(sum with-bar)" "$(line with-empty 3 10 1; sum with-empty)"
is "signs of different colours don't join" "$(sum with-2)" "$(sum without-2)"
is "nor signs under the cursor" "$(sum with-cursor)" "$(sum without-cursor)"
is "nothing on standard error" "$(cat "$out/errors")" ""
kill $app; wait $app 2>/dev/null
exec {DRIVE[1]}>&-
exit $failed
