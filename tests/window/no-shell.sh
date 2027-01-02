#!/bin/bash
# What Vein opens when the shell can't start. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
export XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$(dirname "$conf")"
good=$SHELL
# Without a message, the line of the pane is there.
bottom() { part "8,574 500x24"; }
name() { ask 'echo $0'; }
quit() { kill $app 2>/dev/null; wait $app 2>/dev/null; }

SHELL=$work/none; open; said=$(bottom); shot missing; is "/bin/sh opens for a missing shell" "$(name)" /bin/sh
sleep 5; differs "with a message" "$said" "$(bottom)"
key ctrl+shift+n; shot tab; is "and in a new tab" "$(name)" /bin/sh
key ctrl+shift+d; is "and in a split" "$(name) $(shells)" "/bin/sh 3"; quit
echo echo > "$work/closed"; SHELL=$work/closed; open; is "and for a file that is no program" "$(name)" /bin/sh; quit
echo unknown > "$work/unknown"; chmod +x "$work/unknown"; SHELL=$work/unknown; open; is "and for one in an unknown format" "$(name)" /bin/sh; quit
printf '#!/no/such/program\n' > "$work/lost"; chmod +x "$work/lost"; SHELL=$work/lost; open; is "and for a script whose program is gone" "$(name)" /bin/sh

# The other shells of the window start in the folder of the pane too.
mkdir "$work/here"; run "cd $work/here"; key ctrl+shift+n; is "it starts in the same folder" "$(ask pwd)" "$work/here"; quit

timeout 10 "$vein" -e "$SHELL" 2> "$work/said"; is "a command that can't start opens no shell" "$? $(cat "$work/said")" "1 vein: could not start $SHELL"
"$vein" -e env GOOD=yes "$good" 2>> "$out/errors" & app=$!; opened; is "one that can starts as before" "$(ask 'echo $GOOD')" yes
key ctrl+shift+n; is "and a tab next to it gets /bin/sh" "$(name)" /bin/sh; quit

SHELL=$good; printf 'shell = "%s/unknown"\n' "$work" > "$conf"; open; is "a shell in the settings that can't start" "$(name)" /bin/sh; quit
finish
