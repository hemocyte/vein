#!/bin/bash
# Edits the settings file while Vein runs and checks what changes. Run it like tabs.sh.
# Needs the font Liberation Mono.
source "$(dirname "$0")/lib.sh"
printf '#!/bin/bash\nexport OTHER=yes; exec %s/shell\n' "$work" > "$work/other"; chmod +x "$work/other"
export XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml
quit() { kill $app 2>/dev/null; wait $app 2>/dev/null; }
save() { mkdir -p "$(dirname "$conf")"; printf '%b' "$1" > "$conf"; sleep 1.5; }
size() { ask "stty size"; }
less() { if [ "${2%% *}" -lt "${3%% *}" ] 2>/dev/null; then echo "ok    $1"; else echo "FAIL  $1: '$2' is not fewer rows than '$3'"; failed=1; fi; }

open; normal=$(size)
save "$(cat "$root/docs/config.toml")"; is "the example file is right and has the defaults" "$(size)" "$normal"
save 'font_size = 20\n'; big=$(size)
less "a new file is noticed and a bigger font gives fewer rows" "$big" "$normal"
shot big
save 'font_size = "huge"\n'; broken=$(size)
less "a mistake takes a row for the message" "$broken" "$big"
less "and keeps the font of before" "$broken" "$normal"
shot mistake
save 'font_size = 20\nfont = "No Such Font"\n'; shot missing-font
is "a missing font is reported" "$(size)" "$broken"
save 'font = "Liberation Mono"\n'; shot font
run "printf 'plain \e[1mbold\e[0m \e[3mitalic\e[0m \e[1;3mboth\e[0m\n'"; shot font
key ctrl+shift+t
save "shell = \"$work/other\"\n"
is "the shell of an open tab stays" "$(ask 'echo ${OTHER:-no}')" no
key ctrl+shift+t; is "a new tab runs the new shell" "$(ask 'echo ${OTHER:-no}')" yes
mv "$conf" "$work/real.toml"; ln -s "$work/real.toml" "$conf"; echo 'font_size = 20' > "$work/real.toml"; sleep 1.5
less "a file behind a link is noticed" "$(size)" "$normal"
echo > "$work/real.toml"; sleep 1.5; is "and so is a later change to it" "$(size)" "$normal"
rm "$conf"; sleep 1.5; key ctrl+shift+w; key ctrl+shift+w
is "without the file the defaults are back" "$(size)" "$normal"
quit

printf 'shell = "/no/such/shell"\nrows = oops\n' > "$conf"; open
is "a broken file does not stop Vein from starting" "$(ask 'echo here')" here
shot broken-start; quit
printf 'shell = "/no/such/shell"\n' > "$conf"; open
is "a missing shell falls back to the login shell" "$(ask 'echo ${OTHER:-no}')" no; quit
ln -s "$work/other" linked; printf 'shell = "%s/linked"\n' "$work" > "$conf"; open
is "a shell can be a link" "$(ask 'echo ${OTHER:-no}')" yes; quit
printf 'shell = "%s/other"\n' "$work" > "$conf"; open
is "the first tab runs the shell from the file" "$(ask 'echo ${OTHER:-no}')" yes; quit
finish
