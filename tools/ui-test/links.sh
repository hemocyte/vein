#!/bin/bash
# Clicks on links and checks what the system's opener got. A fake xdg-open writes that down.
# Run it like tabs.sh.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/links; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); mkdir -p "$work/bin" "$work/sub" "$work/nothing"; cd "$work" || exit 2
printf '#!/bin/bash\nPS1="$ " exec /bin/bash --norc --noprofile -i\n' > "$work/shell"; chmod +x "$work/shell"
cat > "$work/bin/xdg-open" <<END
#!/bin/bash
sed -n 's/^SigIgn:\t//p' /proc/\$\$/status > $work/signals
ls /proc/\$\$/fd | grep -vx 255 | tr '\n' ' ' > $work/files
echo "\$#:\$1" >> $work/opened
[ -e $work/slow ] && { sleep 3; touch $work/finished; }
[ ! -e $work/fail ]
END
chmod +x "$work/bin/xdg-open"
source "$root/tools/ui-test/lib.sh"
start() { env PATH="$1" SHELL="$work/shell" "$vein" 2>> "$out/errors" & app=$!; sleep 1.2; }
quit() { kill $app 2>/dev/null; wait $app 2>/dev/null; }

# Clears the window and prints $1, for printf, on the first line.
show() { printf '%s' "$1" > "$work/text"; run "clear; printf \"\$(cat $work/text)\"; echo"; }
# Moves to column $1 of line $2, both from 0.
at() { d move $((18 + (2 * $1 + 1) * 864 / (2 * cols))) $((16 + (2 * $2 + 1) * 568 / (2 * rows))); sleep 0.05; }
# Clicks at column $2 of line $3 while holding $1, and answers what was opened.
click() {
  : > "$work/opened"; at "$2" "${3:-0}"
  [ "$1" = none ] || d press-mods "$1"
  d down; d up; sleep 0.3
  [ "$1" = none ] || d release-mods "$1"
  tr '\n' '|' < "$work/opened"
}

start "$work/bin:$PATH"
size=$(ask "stty size"); rows=${size% *}; cols=${size#* }

show 'see https://example.com/a?b=1&c=2, ok'
is "a plain click opens nothing" "$(click none 8)" ""
is "Ctrl+click opens the address" "$(click ctrl 8)" "1:https://example.com/a?b=1&c=2|"
is "beside the address it opens nothing" "$(click ctrl 1)" ""
is "the opener gets no open files" "$(cat "$work/files")" "0 1 2 "
ignored=$(cat "$work/signals"); is "and does not ignore SIGPIPE, as Vein does" "$((0x${ignored:-1000} & 0x1000))" 0
at 8 0; d press-mods ctrl; sleep 0.2; shot hover; grim -c -g "0,0 900x600" "$out/hand.png"; d release-mods ctrl

long="https://example.com/$(printf 'x%.0s' $(seq "$cols"))/end"
show "$long"
is "an address over two lines opens whole" "$(click ctrl 3 1)" "1:$long|"

show '\e]8;;https://example.com/$(id);"q"\e\\click here\e]8;;\e\\'
is "a named link opens its address, without a shell" "$(click ctrl 3)" '1:https://example.com/$(id);"q"|'
show '\e]8;;javascript:alert(1)\e\\click here\e]8;;\e\\'
is "an unsafe address does not open" "$(click ctrl 3)" ""

echo x > "$work/sub/a.txt"; echo x > "$work/sub/run.sh"; chmod +x "$work/sub/run.sh"
run "cd sub"
show 'a.txt:3:1: error'
is "a file opens from the shell's folder" "$(click ctrl 2)" "1:$work/sub/a.txt|"
show 'run.sh:3: error'
is "a file that can run opens its folder" "$(click ctrl 2)" "1:$work/sub|"
show "\\e]8;;file://$(uname -n)$work/sub/a.txt\\e\\\\name\\e]8;;\\e\\\\"
is "a file address of this computer opens" "$(click ctrl 1)" "1:$work/sub/a.txt|"
show "\\e]8;;file://elsewhere$work/sub/a.txt\\e\\\\name\\e]8;;\\e\\\\"
is "and of another computer does not" "$(click ctrl 1)" ""
shot refused
sleep 5; shot message-gone
differs "the message goes away" "$(md5sum < "$out/message-gone.png")" "$(md5sum < "$out/refused.png")"

show 'https://example.com/mouse'
run "printf '\\e[?1000h\\e[?1006h'; cat > $work/mouse; printf '\\e[?1000l\\e[?1006l'"
is "in a program with the mouse, Ctrl+click goes to the program" "$(click ctrl 8)" ""
is "and Ctrl+Shift+click opens the link" "$(click ctrl+shift 8)" "1:https://example.com/mouse|"
d key Return; key ctrl+d
is "the program saw only the first click" "$(tr -d '\n' < "$work/mouse" | tr '\033' '^')" "^[<16;9;1M^[<16;9;1m"

show 'https://example.com/slow'
before=$(shells); touch "$work/slow"
is "a slow opener is started" "$(click ctrl 8)" "1:https://example.com/slow|"
is "and Vein answers meanwhile" "$(ask 'echo here')" here
is "it runs" "$(shells)" $((before + 1))
quit; sleep 3.2
is "and goes on after Vein has closed" "$(ls "$work/finished")" "$work/finished"
rm "$work/slow"

start "$work/bin:$PATH"; before=$(shells)
show 'https://example.com/fail'; touch "$work/fail"
is "an opener that fails is started" "$(click ctrl 8)" "1:https://example.com/fail|"
sleep 1.2; shot failed
is "and leaves no process behind" "$(shells)" "$before"
quit

start "$work/nothing"

run "echo; echo https://example.com"; click ctrl 8 2; shot no-opener
d move 300 300; sleep 0.3; shot no-opener-away
is "the address does not cover the message" "$(md5sum < "$out/no-opener.png")" "$(md5sum < "$out/no-opener-away.png")"
is "without an opener Vein goes on" "$(shells)" 1
quit
is "nothing on standard error" "$(cat "$out/errors")" ""
exec {DRIVE[1]}>&-
exit $failed
