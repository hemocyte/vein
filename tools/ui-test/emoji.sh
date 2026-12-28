#!/bin/bash
# Shows emoji and reads colours off the screen. Run it like tabs.sh. Needs Python and a colour emoji
# font, such as Ubuntu's fonts-noto-color-emoji.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/emoji; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
export XDG_CONFIG_HOME=$work/conf SHELL=$work/shell; mkdir -p "$XDG_CONFIG_HOME/vein"; echo 'font_size = 20' > "$XDG_CONFIG_HOME/vein/config.toml"
source "$root/tools/ui-test/lib.sh"
"$vein" 2>> "$out/errors" & app=$!; sleep 1.2
grid=$(ask "stty size"); cw=$(awk -v c="${grid#* }" 'BEGIN{print 880/c}'); ch=$(awk -v r="${grid% *}" 'BEGIN{print 580/r}')
# show TEXT   a page with this text from the first cell on, without a cursor
show() { printf '%b' "$1" > page; run "clear; tput civis; cat page; sleep 0.4; read -rsn1"; }
next() { d key space; }
# How many colours lie in cells $1 to $2 of line $3, counted from 0. Grey and the colour of the text don't
# count, so letters and empty boxes give 0.
colours() {
  grim -t ppm -g "$(awk -v w="$cw" -v h="$ch" -v a="$1" -v b="$2" -v l="$3" 'BEGIN{printf "%d,%d %dx%d", 18+a*w, 16+l*h, (b-a)*w, h}')" cells.ppm
  python3 - <<'END'
data = open("cells.ppm", "rb").read().split(b"\n", 3)[3]
pixels = [data[i:i + 3] for i in range(0, len(data), 3)]
print(len({tuple(c >> 4 for c in p) for p in pixels if max(p) - min(p) > 60}))
END
}
# An emoji of one colour still has a few shades of it.
some() { if [ "$1" -gt 1 ]; then echo colours; else echo "only $1"; fi; }

show '😀 plain\n🇩🇰 flag\n👩‍💻 joined\n❤️ heart\n👍🏽 skin\n1️⃣ key\nabc ⚡ ✅\n\e[2m😀\e[0m dim\n\e[7m😀 on white\e[0m\n'
for l in 0 1 2 3 4 5; do is "line $l has a picture" "$(some "$(colours 0 2 $l)")" colours; done
is "the text after it has none" "$(colours 3 9 0)" 0
is "older signs too" "$(some "$(colours 4 6 6)") $(some "$(colours 7 9 6)")" "colours colours"; shot page; next
show '☺ ✔ → ★ 中文\n'; is "signs that are text stay text" "$(colours 0 12 0)" 0; shot text; next
show '😀🧿\n'; shot one; next
# More emoji than fit in the first picture, and then a page of them.
python3 -c "
import sys
print(''.join(chr(c) for c in range(0x1F400, 0x1F4FD)), end='')" > page; run "clear; tput civis; cat page; sleep 0.4; read -rsn1"
is "two hundred different ones" "$(some "$(colours 0 4 0)") $(some "$(colours 0 4 4)")" "colours colours"; shot many; next
key ctrl+plus; key ctrl+plus; show '😀🧿\n'; is "larger" "$(some "$(colours 0 4 0)")" colours; shot larger; next; key ctrl+0
show '😀🧿\n'; shot again; is "the first size again" "$(cmp -s "$out/one.png" "$out/again.png" && echo same)" same; next
key ctrl+shift+s; printf '\e]2;ship 🚀\a' > title; run "tput cnorm; cat title"; short=$(grim -g "20,12 120x20" -t ppm - | md5sum); printf '\e]2;ship 🚀 it\a' > title; run "tput cnorm; cat title"; shot sidebar
differs "the rest of the name is there" "$(grim -g "20,12 120x20" -t ppm - | md5sum)" "$short"
key ctrl+shift+t; empty=$(grim -g "20,68 60x40" -t ppm - | md5sum); key ctrl+shift+w; differs "and the rows below it" "$(grim -g "20,68 60x40" -t ppm - | md5sum)" "$empty"
grim -t ppm -g "20,12 180x20" cells.ppm; is "in the name of a tab" "$(some "$(python3 -c '
d = open("cells.ppm", "rb").read().split(b"\n", 3)[3]
print(len({d[i:i + 3] for i in range(0, len(d), 3) if max(d[i:i + 3]) - min(d[i:i + 3]) > 60}))')")" colours
kill $app; wait $app 2>/dev/null
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
