#!/bin/bash
# The line at the bottom of a pane with the engine and the branch, and the sidebar while it opens and
# closes. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
# Vein asks the shell for versions with -ic. Settings of the user can print something first.
printf '#!/bin/bash\n[ "${1:-}" != -ic ] || { echo "hello 9.9"; echo "$PWD $2" >> %s/asked; exec bash --norc --noprofile "$@"; }\nPS1="$ " exec bash --norc --noprofile -i\n' "$work" > shell; chmod +x shell
mkdir bin; export PATH=$work/bin:$PATH
hang=1073.$$; hanging() { pgrep -c -x -f "sleep $hang"; }   # only those of this run
for e in node bun blood rustc go; do printf '#!/bin/bash\n[ ! -e hang ] || sleep %s\ncat version 2>/dev/null\n' $hang > bin/$e; chmod +x bin/$e; done
export HOME=$work XDG_CONFIG_HOME=$work/conf; conf=$XDG_CONFIG_HOME/vein/config.toml; mkdir -p "$XDG_CONFIG_HOME/vein"
project() { mkdir -p "$1/.git" "$1/deep/er"; echo "ref: refs/heads/$2" > "$1/.git/HEAD"; touch "$1/$3"; }
project node main package.json; project bun main bun.lock; project blood main package.blood; project rust main Cargo.toml; project go main go.mod; project none main README
touch bun/package.json bun/deep/package.json rust/package.json package.json   # the last one is in the home folder
echo "rustc 1.2.3 (abc 2026)" > rust/version; mkdir plain; cp "$(command -v bash)" node/node
"$vein" 2>> "$out/errors" & app=$!; opened

# The engine at the right end of the line, from the strongest colour there. Its version is grey.
engine() { grim -g "780,572 104x14" -t ppm - | python3 -c 'import sys
d = sys.stdin.buffer.read()[-104*14*3:]
best = max((d[i:i+3] for i in range(0, len(d), 3)), key=lambda p: max(p) - min(p)); r, g, b = best
print("nothing" if max(best) - min(best) < 40 else "node" if g > r and g > b else "blood" if r > 200 and g < 100 else "bun" if b > 150 and r > 200 else "go" if b > 180 else "rust" if r > 180 and r > b + 50 else "grey")'; }
line() { grim -g "16,570 400x20" -t ppm - | md5sum; }
near() { python3 -c 'import sys; a, b = (bytes.fromhex(x) for x in sys.argv[1:]); d = max(abs(x - y) for x, y in zip(a, b)); print("yes" if 0 < d < 40 else "no")' "$1" "$2"; }

size=$(ask "stty size"); is "there is no line without a project" "$(pixel 600 580)" "$(pixel 600 540)"
is "a stray file in the home folder counts for nothing" "$(engine)" nothing
for e in node bun blood rust go; do run "cd ~/$e"; sleep 1.2; is "a project of $e" "$(engine)" $e; done; shot go
is "the line has a colour close to the background" "$(near "$(pixel 600 580)" "$(pixel 600 540)")" yes
is "and the pane keeps its size" "$(ask "stty size")" "$size"
run "cd ~/bun/deep/er"; sleep 1.2; is "the lock file at the top counts in every part" "$(engine)" bun
run "cd ~/none"; sleep 1.2; none=$(line); is "a folder without a project has no engine" "$(engine)" nothing
run "cd ~/plain"; sleep 1.2; differs "but it had a branch, and this one has none" "$(line)" "$none"
is "and so no line" "$(pixel 600 580)" "$(pixel 600 540)"
version() { grim -g "848,572 36x14" -t ppm - | md5sum; }
run "cd ~/rust"; sleep 1.4; main=$(line); known=$(version); shot version
is "the shell is asked once for each project" "$(grep -c "^$work/rust " asked)" 1
is "and may not download anything" "$(grep "^$work/rust " asked | grep -c RUSTUP_AUTO_INSTALL=0)" 1
project new main Cargo.toml; echo "rustc 1.2.3" > new/version; run "cd ~/new"; sleep 1.4; is "the same version looks the same" "$(version)" "$known"
project newer main Cargo.toml; echo "rustc 4.5.6" > newer/version; run "cd ~/newer"; sleep 1.4; differs "and another one doesn't" "$(version)" "$known"
project broken main Cargo.toml; run "cd ~/broken"; sleep 1.4; differs "without an answer there is no version" "$(version)" "$known"; is "but the engine" "$(engine)" rust
project strange main Cargo.toml; cp new/version strange; printf '[toolchain]\npath = "/tmp/x"\n' > strange/rust-toolchain.toml; run "cd ~/strange/deep"; sleep 1.4
is "a project that names a program of its own is not asked" "$(grep -c "^$work/strange " asked)" 0; is "but its engine shows" "$(engine)" rust
project stuck main Cargo.toml; touch stuck/hang; run "cd ~/stuck"; sleep 1.4; is "an engine that hangs holds nothing up" "$(ask pwd)" "$work/stuck"
is "and is asked" "$(hanging)" 1; since=$SECONDS
run "cd ~/rust"; sleep 1.4
run "echo 'ref: refs/heads/other' > .git/HEAD"; sleep 1.2; changed=$(line); differs "a checkout shows" "$changed" "$main"
run "../node/node -c 'echo; sleep 2; true'"; sleep 1.2; is "a program of an engine counts more than the project" "$(engine)" node; shot running
sleep 1.6; is "until it ends" "$(engine)$(line)" "rust$changed"
# Three programs called node: the one of the shell, a link to it, and another file.
printf '#include <stdio.h>\n#include <string.h>\n#include <unistd.h>\nint main(int n, char **a) { if (n > 1 && !strcmp(a[1], "--version")) { FILE *f = fopen("%s/started", "a"); fprintf(f, "%%s\\n", a[0]); fclose(f); puts("v7.8.9"); } else { puts(""); sleep(2); } }\n' "$work" > node.c
mkdir real other; clang -o real/node node.c && cp real/node other/node; rm bin/node; ln -s ../real/node bin/node; project web main package.json
run "cd ~/web"; sleep 1.4; web=$(version); differs "Node has a version" "$web" "$known"
run "node"; sleep 1.2; is "also while the same file runs" "$(engine) $(version)" "node $web"; sleep 1.5
run "../other/node"; sleep 1.2; differs "but not while another file does" "$(version)" "$web"; is "which keeps its name" "$(engine)" node; shot other; sleep 1.5
is "and which Vein never starts" "$(sort -u started)" node; run "cd ~/rust"; sleep 1.4

key ctrl+shift+d; is "a split starts with the line of its folder" "$(engine)" rust
left=$(grim -g "16,570 100x20" -t ppm - | md5sum); is "the same in both" "$(grim -g "462,570 100x20" -t ppm - | md5sum)" "$left"; shot split
is "also at the right end" "$(grim -g "336,570 100x20" -t ppm - | md5sum)" "$(grim -g "782,570 100x20" -t ppm - | md5sum)"
tty=$(ask tty); press 100 580; differs "a click on the line focuses the pane" "$(ask tty)" "$tty"
run "printf '\e[?1003h\e[?1006h'; cat -v > $work/mouse; printf '\e[?1003l\e[?1006l'"
d move 100 300; d move 100 580; d move 120 580; d down; d up; key Return; key ctrl+d
is "its program hears of the pointer above the line only" "$(grep -o '\[<[0-9]*' "$work/mouse" | tr '\n' ' ')" "[<35 "
key ctrl+shift+w; sleep 0.3

rows=$(ask "stty size"); echo 'info_bar = false' > "$conf"; sleep 1.6; more=$(ask "stty size")
is "without it there is more room" "$([ "${more% *}" -gt "${rows% *}" ] && echo yes)" yes; is "and no line" "$(pixel 600 580)" "$(pixel 600 540)"; shot off
echo 'info_bar = true' > "$conf"; sleep 1.6; is "it comes back" "$(ask "stty size")" "$rows"

# How far to the right the sidebar reaches, from the ground between it and the pane.
edge() { grim -g "0,300 300x1" -t ppm - | python3 -c 'import sys
d = sys.stdin.buffer.read()[-900:]; n = 0
while n < 300 and d[n*3:n*3+3] == d[:3]: n += 1
print(n)'; }
run "trap 'echo x >> $work/sizes' WINCH; clear"; shut=$(edge)
d key ctrl+shift+s; seen=(); for _ in 1 2 3 4 5 6 7 8; do seen+=("$(edge)"); done; sleep 0.3; open=$(edge)
echo "      widths while it opens: ${seen[*]}, then $open"
is "the sidebar opens bit by bit" "$(for w in "${seen[@]}"; do [ "$w" -gt "$shut" ] && [ "$w" -lt "$open" ] && echo yes; done | head -1)" yes
key Return; is "the program hears of one new size" "$(wc -l < sizes)" 1
d key ctrl+shift+s; seen=(); for _ in 1 2 3 4 5 6 7 8; do seen+=("$(edge)"); done; sleep 0.3
is "and it closes bit by bit" "$(for w in "${seen[@]}"; do [ "$w" -gt "$shut" ] && [ "$w" -lt "$open" ] && echo yes; done | head -1) $(edge)" "yes $shut"
key Return; is "with one new size" "$(wc -l < sizes)" 2
d key ctrl+shift+s; d key ctrl+shift+s; sleep 0.4; is "twice in a row ends where it began" "$(edge)" "$shut"
d key ctrl+shift+s; sleep 0.05; d key ctrl+shift+t; sleep 0.4; is "a new tab in the middle of it" "$(edge)" "$open"; shot tab
key Return; size=$(ask "stty size"); key ctrl+shift+Tab; is "has the size of the first one" "$(ask "stty size")" "$size"
ticks() { cut -d' ' -f14,15 /proc/$app/stat | tr ' ' + | bc; }
echo 'cursor_blink = false' > "$conf"; sleep 1.5; before=$(ticks); sleep 2; is "nothing moves afterwards" "$([ $(($(ticks) - before)) -le 2 ] && echo yes)" yes
while [ $((SECONDS - since)) -lt 13 ]; do sleep 0.5; done; run true; sleep 0.3; is "an engine that hangs is ended" "$(hanging)" 0
project again main Cargo.toml; touch again/hang; run "cd ~/again"; sleep 1.4; is "an engine hangs again" "$(hanging)" 1
key ctrl+shift+q; sleep 0.5; is "and ends with the window" "$(hanging) $(kill -0 $app 2>/dev/null && echo open)" "0 "
is "nothing on standard error" "$(cat "$out/errors")" ""

"$vein" 2>> "$out/errors" & app=$!; opened; run "cd ~/stuck"; sleep 1.4; is "an engine hangs in a new window" "$(hanging)" 1
watchers() { pgrep -c -f "^/bin/sh -c exec 3<&0; .*$work/"; }; is "and has a watcher" "$(watchers)" 1
kill -9 $app; wait $app 2>/dev/null; sleep 0.3; is "and ends when Vein is killed" "$(hanging)" 0; is "with its watcher" "$(watchers)" 0
kill $app 2>/dev/null; pkill -x -f "sleep $hang"
exec {DRIVE[1]}>&-
exit $failed
