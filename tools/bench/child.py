"""Runs inside a terminal: pours text in, waits until the terminal has read it all, and saves the speed."""
import json, os, sys, termios, time, tty

MB = 1_000_000


def data(kind):
    if kind == "plain":
        block = "".join("The quick brown fox jumps over the lazy dog %06d while the shell scrolls by.\r\n" % i for i in range(2000))
    elif kind == "colour":
        block = "".join("\x1b[38;2;%d;%d;%dmcolour\x1b[0m \x1b[1;3%dmbold\x1b[0m %06d\r\n" % (i % 256, i * 7 % 256, i * 13 % 256, i % 8, i) for i in range(2000))
    else:
        block = "".join("héllo wörld 漢字かな交じり文 привет ελληνικά %06d ✓ │ ─ ┼\r\n" % i for i in range(2000))
    return block.encode()


def sync(fd):
    """The reply to a cursor query comes only after everything before it was read."""
    os.write(1, b"\x1b[6n")
    got = b""
    while not got.endswith(b"R"):
        got += os.read(fd, 64)


out, size_mb = sys.argv[1], int(sys.argv[2])
saved = termios.tcgetattr(0)
tty.setraw(0)
time.sleep(0.8)  # lets the window settle at its final size
result = {"grid": list(os.get_terminal_size())}
for kind in ("plain", "colour", "unicode"):
    block = data(kind)
    n = size_mb * MB // len(block) + 1
    sync(0)
    t = time.perf_counter()
    for _ in range(n):
        view = memoryview(block)
        while view:
            view = view[os.write(1, view):]
    sync(0)
    result[kind] = n * len(block) / MB / (time.perf_counter() - t)
termios.tcsetattr(0, termios.TCSADRAIN, saved)
with open(out + ".part", "w") as f:
    json.dump(result, f)
os.rename(out + ".part", out)
time.sleep(10)  # run.py reads the terminal's memory and then stops it
