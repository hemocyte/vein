#!/bin/bash
# Types on a Danish keyboard: the letters æ ø å, the signs behind AltGr, dead keys, and the shortcuts.
# Run it like tabs.sh. Needs jq.
export VEIN_LAYOUT=dk
source "$(dirname "$0")/lib.sh"
export HOME=$work XDG_STATE_HOME=$work/state XDG_CONFIG_HOME=$work/conf LANG=C.UTF-8; no_sidebar
mkdir -p "$work/conf/vein"; printf '[keys]\nsplit_below = "ctrl+/"\n' > "$work/conf/vein/config.toml"
"$vein" 2>> "$out/errors" & app=$!; opened
# types WHAT EXPECTED COMMAND...   what a program without line editing gets from the keys of COMMAND.
types() {
  local what=$1 want=$2; shift 2; rm -f got
  run "stty -echo -icanon -isig -ixon -iexten; head -z -n 1 > got; stty sane"; "$@"; d key ctrl+space; sleep 0.2
  is "$what" "$(tr -d '\0' < got)" "$want"
}
dead() { for k in "$@"; do d key "$k"; done; }

types "the letters" "æøå ÆØÅ" d type "æøå ÆØÅ"
types "the signs behind AltGr" '@{}[]|\$£€' d type '@{}[]|\$£€'
types "the other signs" "+-*/<>_;:,.\"'!#%&()=?§½¤" d type "+-*/<>_;:,.\"'!#%&()=?§½¤"
types "a dead key and the space bar" "~^\`'" dead dead_tilde space dead_circumflex space dead_grave space dead_acute space
types "a dead key and a letter" "éüñâà" dead dead_acute e dead_diaeresis u dead_tilde n dead_circumflex a dead_grave a
types "a dead key twice" "~^" dead dead_tilde dead_tilde dead_circumflex dead_circumflex
types "a dead key before other signs" "~/~.^/" dead dead_tilde slash dead_tilde period dead_circumflex slash
types "a dead key before Escape" x dead dead_tilde Escape x
types "Ctrl with a sign behind AltGr" $'\e\x1d\x1c' dead ctrl+bracketleft ctrl+bracketright ctrl+backslash
types "Ctrl with an underscore" $'\x1f' dead ctrl+shift+minus
types "Insert, alone and with Ctrl" $'\e[2~\e[2;5~' dead Insert ctrl+Insert
types "Alt with a letter" $'\ea\eå' dead alt+a alt+aring
types "Ctrl with a letter" $'\x01\x05\x17' dead ctrl+a ctrl+e ctrl+w

key ctrl+shift+r; d type "blåbærgrød @[]"; dead dead_tilde space dead_acute e; key Return
is "the same in the name of a tab" "$(window)" "blåbærgrød @[]~é"
key ctrl+shift+n; key ctrl+shift+r; d type to; key Return
key alt+1; is "Alt with a digit" "$(window)" "blåbærgrød @[]~é"
key ctrl+shift+d; is "a split" "$(shells)" 3
grid() { ask "stty size"; }
usual=$(grid); key ctrl+plus; larger=$(grid); differs "Ctrl and plus" "$larger" "$usual"
key ctrl+KP_Add; differs "on the number pad too" "$(grid)" "$larger"; shot larger
key ctrl+shift+Tab; other=$(grid); key ctrl+minus; differs "Ctrl and minus, in another tab" "$(grid)" "$other"
key ctrl+Tab; is "every tab changes" "$(grid)" "$larger"
key ctrl+0; is "Ctrl and 0" "$(grid)" "$usual"
d hold ctrl+minus; key ctrl+minus; small=$(grid); key ctrl+minus; is "there is a smallest size" "$(grid)" "$small"; shot smallest
key ctrl+0; is "and back" "$(grid)" "$usual"
key ctrl+slash; is "a shortcut with a sign that needs Shift" "$(shells)" 4
key ctrl+shift+q; wait $app 2>/dev/null
finish
