#!/bin/bash
# Looks at when pictures of programs that redraw a lot get to the screen, and how often a program that prints piece by
# piece wakes Vein. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
cat > draw.py <<'P'
import os, sys, time
out = lambda b: os.write(1, b)
def pieces(*all):
    for b in all: out(b); time.sleep(.0002)
what = sys.argv[1]; out(b"\x1b[2J\x1b[?25h"); time.sleep(.3)
if what == "pages":    # as `less` does it: a wiped line, then a page in pieces of a kilobyte
    for i in range(20): pieces(b"\r\x1b[K", *[(b"page %02d " % i * 13)[:78] * 13 + b"\r\n"] * 4, b":"); time.sleep(.1)
elif what == "hidden": # as vim does it: without a cursor until all of it is there
    for i in range(20): pieces(b"\x1b[?25l\x1b[H", b"first %d" % i); time.sleep(.0015); out(b" second\x1b[?25h"); time.sleep(.1)
else:                  # pictures without a pause, each larger than one read, marked with mode 2026
    cells = lambda n, i: b"".join(b"\x1b[48;2;%d;%d;%dm %02d" % (n * 5, i * 9, j * 6, n) for j in range(24))
    all = [b"\x1b[?2026h" + b"\x1b[H".join([b""] + [b"\r\n".join(cells(n, i) for i in range(20))] * 30) + b"\x1b[0m\x1b[?2026l" for n in range(15)]
    end = time.time() + 3; all = b"".join(all)
    while time.time() < end:
        b = memoryview(all)
        while b: b = b[out(b):]
P
# Shows what `draw.py $1` draws, and writes down when Vein gave a picture to the compositor, in ms.
watch() {
  WAYLAND_DEBUG=1 "$vein" -e python3 draw.py "$1" 2> log; grep '^vein' log >> "$out/errors"; grep -E 'wl_surface[#@][0-9]+\.commit' log > "$1"
}
# How many frames the last 20 pictures took, with a pause of 50 ms between them, and the time in ms that nine of
# ten frames came after the one before.
frames() { python3 - "$1" <<'P'
import re, sys
t = []
for l in open(sys.argv[1]):
    h, m, s = re.search(r"\[\s*(?:(\d+):(\d+):)?([\d.]+)\]", l).groups(0)
    t.append(float(h) * 3600e3 + float(m) * 60e3 + float(s) * (1e3 if h or m else 1))
gaps = [b - a for a, b in zip(t, t[1:])]; pauses = [i for i, g in enumerate(gaps) if g > 50]
print(len(t) - pauses[-20] - 1 if len(pauses) >= 20 else 0, int(sorted(gaps[5:])[int(len(gaps[5:]) * .9)]))
P
}
watch pages; read -r n _ < <(frames pages); echo "20 pages took $n frames"
is "a page is shown whole" "$([ "$n" -le 28 ] && echo yes || echo "no, 20 pages took $n frames")" yes
watch hidden; read -r n _ < <(frames hidden); echo "20 pictures took $n frames"
is "nothing is shown while the cursor is hidden" "$([ "$n" -le 28 ] && echo yes || echo "no, 20 pictures took $n frames")" yes
watch flood; read -r _ gap < <(frames flood); echo "$gap ms between two frames"
is "pictures without a pause are shown" "$([ "$gap" -le 30 ] && echo yes || echo "no, only after $gap ms")" yes

# Prints words, each on its own, for the seconds in $1.
cat > drip.py <<'P'
import os, sys, time
end = time.time() + float(sys.argv[1])
while time.time() < end:
    for i in range(100): os.write(1, b"word " if i % 12 else b"\r\n")
P
# How often Vein woke up in a second.
woke() {
  local a b; a=$(cat /proc/$app/task/*/status | awk '/^voluntary/ { n += $2 } END { print n }'); sleep 1
  b=$(cat /proc/$app/task/*/status | awk '/^voluntary/ { n += $2 } END { print n }'); echo $((b - a))
}
open
d type "python3 drip.py 4"; d key Return; sleep 0.8; n=$(woke); echo "$n wakeups in a second"
is "a drip is read a few times for every frame" "$([ "$n" -le 5000 ] && echo yes || echo "no, Vein woke $n times")" yes
sleep 2.8; d type "python3 drip.py 5"; d key Return; sleep 0.5; key ctrl+shift+t; sleep 0.8; n=$(woke); echo "$n wakeups in a second"
is "a drip in a hidden tab too" "$([ "$n" -le 5000 ] && echo yes || echo "no, Vein woke $n times")" yes
sleep 3.2; n=$(woke); echo "$n wakeups in a second"
is "it is quiet after a drip" "$([ "$n" -le 100 ] && echo yes || echo "no, Vein woke $n times")" yes

# Pastes more than the terminal keeps for a program that reads nothing.
python3 - > copy.sh <<'P'
import base64
print("printf '\\033]52;c;%s\\a'" % base64.b64encode(b"some line of a script\n" * 400).decode())
P
key ctrl+shift+t; run "bash copy.sh"; run "sleep 3"; for _ in 1 2 3; do key ctrl+shift+v; key Return; done; n=$(woke); echo "$n wakeups in a second"
is "it is quiet while a program doesn't read its input" "$([ "$n" -le 100 ] && echo yes || echo "no, Vein woke $n times")" yes
sleep 1.5; key ctrl+c; run clear; d type "stty -icanon -echo; sleep 1; head -c 20000 | wc -c > count; exit"; d key Return
for _ in 1 2 3; do key ctrl+shift+v; key Return; done; sleep 1
is "and the program gets all of it when it reads" "$(cat count)" 20000
quit
finish
