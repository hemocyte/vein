#!/bin/bash
# Signs that the chosen font lacks: from another font, joined letters, and emoji that count as text. Run it
# like tabs.sh. tools/bench/get-sway.sh gets the fonts.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/signs; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
all=${VEIN_TOOLS:-$HOME/.cache/vein-tools}/sway/usr/share/fonts/truetype
mkdir jetbrains dejavu emoji
cp "$all/jetbrains-mono/JetBrainsMono-Regular.ttf" jetbrains; cp "$all/dejavu/DejaVuSansMono.ttf" dejavu; cp /usr/share/fonts/truetype/noto/NotoColorEmoji.ttf emoji
export FONTCONFIG_FILE=$work/fonts.conf XDG_CONFIG_HOME=$work/conf SHELL=$work/shell HOME=$work; mkdir -p "$XDG_CONFIG_HOME/vein"
printf 'font = "JetBrains Mono"\nfont_size = 20\ncursor_blink = false\n' > "$XDG_CONFIG_HOME/vein/config.toml"
source "$root/tools/ui-test/lib.sh"
# start FOLDER...   opens Vein with only the fonts in these folders
start() {
  # `ui` itself looks in the sans-serif font too, so that is one without these signs.
  { echo '<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd"><fontconfig>'; printf '<dir>%s</dir>' "$@"
    printf '<cachedir>%s/cache</cachedir><match target="pattern"><edit name="family" mode="append" binding="strong"><string>JetBrains Mono</string></edit></match></fontconfig>' "$work"; } > "$FONTCONFIG_FILE"
  "$vein" 2>> "$out/errors" & app=$!; sleep 1.2
  local grid; grid=$(ask "stty size"); cw=$(awk -v c="${grid#* }" 'BEGIN{print 880/c}'); ch=$(awk -v r="${grid% *}" 'BEGIN{print 580/r}')
}
stop() { kill $app; wait $app 2>/dev/null; }
show() { printf '%b' "$1" > page; run "clear; tput civis; cat page; sleep 0.4; read -rsn1"; }
next() { d key space; }
# cells FROM TO LINE   a picture of these cells, counted from 0, as cells.ppm
cells() { grim -t ppm -g "$(awk -v w="$cw" -v h="$ch" -v a="$1" -v b="$2" -v l="$3" 'BEGIN{printf "%d,%d %dx%d", 18+a*w, 16+l*h, (b-a)*w, h}')" cells.ppm; }
# What is in them: nothing, letters or colours.
holds() {
  cells "$@"; python3 - <<'END'
data = open("cells.ppm", "rb").read().split(b"\n", 3)[3]
seen = {data[i:i + 3] for i in range(0, len(data), 3)}
print("colours" if sum(max(p) - min(p) > 60 for p in seen) > 1 else "nothing" if len(seen) < 3 else "letters")
END
}
kept() { cells "$@"; md5sum < cells.ppm; }

page='\u2714 \u2318\n\u0628\u064e\n\U1f43f lone\n\U1f43fx\n\U1f43f'
start "$work/jetbrains"; show "$page"; box=$(kept 0 1 0); shot boxes; next; stop
start "$work/jetbrains" "$work/dejavu" "$work/emoji"; show "$page"; shot found
sign=$(kept 0 1 0); differs "a sign from another font" "$sign" "$box"; is "and one more" "$(holds 2 3 0)" letters
is "a letter of two characters is drawn once" "$(holds 0 1 1) $(holds 1 3 1)" "letters nothing"
is "an emoji that counts as text has its colours" "$(holds 0 1 2)" colours
is "and two cells where there is room" "$(holds 1 2 2) $(holds 1 2 4)" "colours colours"
is "but only one before a letter" "$(holds 0 1 3) $(holds 1 2 3)" "colours letters"
next; show '\e[7m\U1f43f \u2714\e[0m\n'; is "in reverse too" "$(holds 0 1 0)" colours; next
key ctrl+plus; key ctrl+plus; show "$page"; is "and larger" "$(holds 0 1 2)" colours; next; key ctrl+0
show "$page"; is "the first size again" "$(kept 0 1 0)" "$sign"; next
printf '\e]2;a \U1f43f \u2714 b\a' > title; run "tput cnorm; cat title"; key ctrl+shift+s; shot name
grim -t ppm -g "33,12 14x20" cells.ppm; differs "in the name of a tab it is a picture in one colour" "$(md5sum < cells.ppm)" "$(grim -t ppm -g "33,60 14x20" - | md5sum)"
stop
# Every sign there is, a few thousand at a time. None may stop Vein, or make it slow.
start "$work/jetbrains" "$work/dejavu" "$work/emoji"
python3 -c "
for block in (0x2000, 0x4e00, 0x1f000, 0xe000, 0x10fff0): print(''.join(chr(c) for c in range(block, min(block + 3000, 0x110000)) if not 0xd800 <= c < 0xe000))" > many
begin=$(date +%s%N); run "clear; cat many; echo done > end"; for _ in $(seq 100); do [ -s end ] && break; sleep 0.05; done
is "thousands of signs take less than two seconds" "$([ $((($(date +%s%N) - begin) / 1000000)) -lt 2000 ] && echo yes)" yes; shot many
is "and Vein goes on" "$(ask 'echo ok')" ok
stop
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
