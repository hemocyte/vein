#!/bin/bash
# Looks at when pictures of programs that redraw a lot get to the screen. Run it like tabs.sh.
source "$(dirname "$0")/lib.sh"
cat > draw.py <<'P'
import os, sys, time
out = lambda b: os.write(1, b)
out(b"\x1b[2J\x1b[?25h"); time.sleep(.3)
# Pictures without a pause, each larger than one read, marked with mode 2026.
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
watch flood; read -r _ gap < <(frames flood); echo "$gap ms between two frames"
is "pictures without a pause are shown" "$([ "$gap" -le 30 ] && echo yes || echo "no, only after $gap ms")" yes
finish
