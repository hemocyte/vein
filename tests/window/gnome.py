#!/usr/bin/env python3
"""Moves, resizes, enlarges and hides Vein in GNOME's window manager. Run it from the project folder:
     scripts/mutter.sh tests/window/gnome.py [path to vein]
   Needs python3-gi. What Vein and the window manager said to each other goes to build/window/gnome."""
import os
import re
import subprocess
import sys
import time

from gi.repository import Gio, GLib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VEIN = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else f"{ROOT}/build/vein")
OUT = f"{ROOT}/build/window/gnome"
WORK = os.environ["XDG_RUNTIME_DIR"]
CALLS, SIZES, SHELL = f"{OUT}/calls", f"{WORK}/sizes", f"{WORK}/shell"
SCREEN = (1920, 1080)
SUPER, ARROW_LEFT = 125, 105
HIDE, ENLARGE = 1, 2

# The keyboard and mouse of GNOME's remote desktop.
NAME = "org.gnome.Mutter.RemoteDesktop"
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
session = bus.call_sync(NAME, "/" + NAME.replace(".", "/"), NAME, "CreateSession", None, None, 0, -1).unpack()[0]


def send(method, types="", *values):
    args = GLib.Variant(f"({types})", values) if types else None
    bus.call_sync(NAME, session, f"{NAME}.Session", method, args, None, 0, -1)


pointer = [0, 0]


def move(x, y):
    send("NotifyPointerMotionRelative", "dd", x - pointer[0], y - pointer[1])
    pointer[:] = [x, y]
    time.sleep(0.02)


def button(down):
    send("NotifyPointerButton", "ib", 0x110, down)
    time.sleep(0.1)


def keys(*codes):
    for code in codes:
        send("NotifyKeyboardKeycode", "ub", code, True)
    for code in reversed(codes):
        send("NotifyKeyboardKeycode", "ub", code, False)
    time.sleep(0.4)


def calls():
    with open(CALLS) as f:
        return f.read()


def count(pattern):
    return len(re.findall(pattern, calls()))


def last(pattern):
    return re.findall(pattern, calls())[-1]


def size():
    return tuple(int(n) for n in last(r"xdg_toplevel#\d+\.configure\((\d+), (\d+), "))


def shell_sizes():
    with open(SIZES) as f:
        return f.read().splitlines()


def window():
    """The place and the size of the window. The place is the pointer minus where it is in the window."""
    move(960, 540)
    move(961, 540)
    time.sleep(0.2)
    x, y = last(r"wl_pointer#\d+\.(?:motion|enter)\(.*?, (-?[\d.]+), (-?[\d.]+)\)")
    return (round(pointer[0] - float(x)), round(pointer[1] - float(y)), *size())


def drag(x, y, dx, dy, steps=12):
    """From a point in the window."""
    x, y = x + box[0], y + box[1]
    move(x, y)
    button(True)
    for i in range(1, steps + 1):
        move(x + dx * i / steps, y + dy * i / steps)
    button(False)
    time.sleep(0.4)


def press(which):
    move(box[0] + 24 + 18 * which, box[1] + 20)
    button(True)
    button(False)
    time.sleep(0.8)


failed = False


def check(what, got, want, slack=0):
    global failed
    if isinstance(want, tuple):
        ok = len(got) == len(want) and all(abs(a - b) <= slack for a, b in zip(got, want))
    else:
        ok = got == want
    failed |= not ok
    print(f"ok    {what}" if ok else f"FAIL  {what}: got {got}, expected {want}", flush=True)


def check_drag(what, start, by, change):
    """`change` is what the drag does to the place and the size."""
    global box
    want = tuple(a + b for a, b in zip(box, change))
    drag(*start, *by)
    box = window()
    # The mouse of the test rounds.
    check(what, box, want, slack=1)


os.makedirs(OUT, exist_ok=True)
with open(SHELL, "w") as f:
    f.write(f"#!/bin/bash\ntrap 'stty size >> {SIZES}' WINCH\nstty size >> {SIZES}\nwhile :; do sleep 0.02; done\n")
os.chmod(SHELL, 0o755)
# The places below are those with a sidebar.
os.makedirs(f"{os.environ['XDG_STATE_HOME']}/vein")
with open(f"{os.environ['XDG_STATE_HOME']}/vein/tabs.json", "w") as f:
    f.write('{"sidebar": true}')
# Before Vein, because a program can miss the first key of a new keyboard.
send("Start")
send("NotifyPointerMotionRelative", "dd", -5000, -5000)
app = subprocess.Popen([VEIN, "-e", SHELL], stderr=open(CALLS, "w"), env=dict(os.environ, WAYLAND_DEBUG="1"))
time.sleep(1.5)
box = window()
drag(300, 5, 7, 7)  # The first drag tells which size the window has.
box = window()

w, h = box[2:]
check_drag("the ground at the top moves the window", (300, 5), (-60, 40), (-60, 40, 0, 0))
check_drag("the empty sidebar too", (100, h - 60), (30, -20), (30, -20, 0, 0))
check_drag("the right side", (w - 3, 300), (80, 0), (0, 0, 80, 0))
check_drag("the bottom", (400, h - 3), (0, 50), (0, 0, 0, 50))
check_drag("the left side", (3, 300), (-40, 0), (-40, 0, 40, 0))
check_drag("the top", (400, 1), (0, -30), (0, -30, 0, 30))
w, h = box[2:]
check_drag("the corner at the bottom right", (w - 3, h - 3), (-50, -40), (0, 0, -50, -40))
check_drag("the corner at the top left", (3, 2), (20, 10), (20, 10, -20, -10))
w, h = box[2:]
check_drag("the corner at the top right", (w - 3, 2), (30, -10), (0, -10, 30, 10))
w, h = box[2:]
check_drag("the corner at the bottom left", (3, h - 3), (-15, 25), (-15, 0, 15, 25))

w, h = box[2:]
asked, told = count(r"xdg_toplevel#\d+\.configure"), len(shell_sizes())
drag(w - 3, h - 3, -300, -200, steps=150)
box = window()
check("a long drag ends at the right size", box[2:], (w - 300, h - 200), slack=1)
print(f"      {count(r'xdg_toplevel#\d+\.configure') - asked} sizes for Vein, {len(shell_sizes()) - told} for the shell")
in_shell = shell_sizes()[-1]
time.sleep(0.5)
check("and the shell has it by then", shell_sizes()[-1], in_shell)

normal, resizes = box[2:], count(r"\.resize\(")
press(ENLARGE)
box = window()
check("the third button fills the screen", box, (0, 0, *SCREEN))
drag(1918, 500, -100, 0)
drag(1917, 1078, -100, -100)
check("then no edge does anything", (count(r"\.resize\(") - resizes, *size()), (0, *SCREEN))
drag(600, 4, 50, 200)
box = window()
check("the top pulls it out of full size", box[2:], normal, slack=1)
press(ENLARGE)
box = window()
press(ENLARGE)
box = window()
check("and so does the button", box[2:], normal, slack=1)
check("in the shell too", shell_sizes()[-1], in_shell)
check_drag("where the edges work again", (box[2] - 3, 200), (40, 0), (0, 0, 40, 0))

keys(SUPER, ARROW_LEFT)
box = window()
half = (0, 0, SCREEN[0] // 2, SCREEN[1])
check("Super+Left puts it in the left half", box, half, slack=1)
drag(400, 1077, 0, -60)
check("where the bottom stays", window(), half, slack=1)
check_drag("and the free side moves", (box[2] - 3, 500), (100, 0), (0, 0, 100, 0))
keys(SUPER, ARROW_LEFT)
box = window()
# Which size it gets is up to the window manager, which remembers an older one here.
check("Super+Left again takes it out of the half", box[2] < half[2] and box[3] < half[3], True)

hidden = count(r"\.set_minimized\(")
press(HIDE)
left = last(r"wl_pointer#\d+\.(enter|leave)\(")
check("the second button hides the window", f"{count(r'\.set_minimized\(') - hidden} {left}", "1 leave")
check("and Vein goes on", app.poll(), None)
shapes = sorted(set(int(n) for n in re.findall(r"set_shape\(\d+, (\d+)\)", calls())))
check("every side and corner has its pointer", [n for n in shapes if n >= 18], list(range(18, 26)))
app.terminate()
app.wait()
sys.exit(failed)
