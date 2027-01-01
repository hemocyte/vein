"""Compares terminals inside the virtual display. Started by scripts/bench.sh.

A name such as `old=/path/to/vein` measures another Vein under that name. A copy of the same one shows the noise.
"""
import json, os, random, re, statistics as st, subprocess as sp, sys, threading, time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "build/bench")
HERE = os.path.join(ROOT, "bench")
# The same font and 10,000 lines of history, and 60 rows of 240 or 241 columns in a window of 1920x1080. Vein's
# settings are in bench/vein.
TERMINALS = {
    "vein": [ROOT + "/build/vein"],
    "alacritty": ["alacritty", "--config-file", "/dev/null", "-o", 'font.normal.family="Liberation Mono"', "-o", "font.size=9.75",
                  "-o", "font.offset.y=3", "-o", "scrolling.history=10000"],
    "foot": ["foot", "--config=/dev/null", "--font=Liberation Mono:size=9.75", "-o", "line-height=13.5", "-o", "scrollback.lines=10000"],
}
mapped = []


def caller():
    """The process that started scripts/bench.sh, which became the one that started this."""
    return int(open(f"/proc/{os.getppid()}/stat").read().rsplit(")", 1)[1].split()[1])


CALLER = caller()


def listen():
    p = sp.Popen(["swaymsg", "-r", "-m", "-t", "subscribe", '["window"]'], stdout=sp.PIPE, text=True)
    for line in p.stdout:
        t = time.perf_counter()
        if '"change": "new"' in line or '"change":"new"' in line:
            mapped.append(t)


def keep_busy():
    """Keeps one core busy. Otherwise the processor falls asleep between two starts, and about half of the windows
    come later. The loop ends by itself when this program is gone, also after it was killed."""
    loop = "import os, sys\nwhile os.getppid() == int(sys.argv[1]): pass"
    p = sp.Popen([sys.executable, "-c", loop, str(os.getpid())])
    os.sched_setaffinity(p.pid, {max(os.sched_getaffinity(0))})


def show_sidebar(shown):
    """Without it, a Vein has as many columns as the others. This never touches the user's own file."""
    os.environ["XDG_STATE_HOME"] = OUT + "/state"
    os.makedirs(OUT + "/state/vein", exist_ok=True)
    with open(OUT + "/state/vein/tabs.json", "w") as f:
        json.dump({"sidebar": shown}, f)


def start(name, *cmd):
    if caller() != CALLER:
        raise SystemExit("the script that started this was stopped")
    seen = len(mapped)
    t = time.perf_counter()
    p = sp.Popen(TERMINALS[name] + (["-e", *cmd] if cmd else []), stdout=sp.DEVNULL, stderr=sp.DEVNULL)
    while len(mapped) == seen:
        if time.perf_counter() - t > 10:
            raise SystemExit(name + " never opened a window")
        time.sleep(0.0005)
    return p, (mapped[-1] - t) * 1000


def stop(p):
    p.terminate()
    try:
        p.wait(3)
    except sp.TimeoutExpired:
        p.kill()
        p.wait()
    time.sleep(0.15)


def memory(pid):
    """Memory of its own plus its share of libraries, and what it holds on the GPU, in MB."""
    text = open(f"/proc/{pid}/smaps_rollup").read()
    pss = int(re.search(r"^Pss:\s+(\d+)", text, re.M)[1]) / 1000
    clients = {}
    for fd in os.listdir(f"/proc/{pid}/fdinfo"):
        try:
            info = open(f"/proc/{pid}/fdinfo/{fd}").read()
        except OSError:
            continue
        client = re.search(r"drm-client-id:\s+(\d+)", info)
        if client:
            unit = {"KiB": 1.024e-3, "MiB": 1.048576, None: 1e-6}
            clients[client[1]] = sum(int(v) * unit[u or None] for v, u in re.findall(r"drm-total-\S+:\s+(\d+)(?: (KiB|MiB))?", info))
    return pss, sum(clients.values())


def main():
    what, rounds = sys.argv[1], int(sys.argv[2])
    names = sys.argv[3].split(",") if len(sys.argv) > 3 else list(TERMINALS)
    for i, name in enumerate(names):
        if "=" in name:
            names[i], program = name.split("=", 1)
            TERMINALS[names[i]] = [program]
    threading.Thread(target=listen, daemon=True).start()
    time.sleep(0.3)
    show_sidebar(what in ("start", "tabs"))
    if os.environ.get("VEIN_BUSY", "1" if what == "start" else "0") == "1":
        keep_busy()
    res = {n: {} for n in names}
    add = lambda n, k, v: res[n].setdefault(k, []).append(v)
    if what == "start":
        for n in names:
            stop(start(n, "sleep", "30")[0])  # fills the caches
        for i in range(rounds):
            for n in random.sample(names, len(names)):
                p, ms = start(n, "sleep", "30")
                add(n, "start_ms", ms)
                if i < 8:
                    time.sleep(0.6)
                    pss, gpu = memory(p.pid)
                    add(n, "memory_mb", pss)
                    add(n, "gpu_mb", gpu)
                stop(p)
    elif what == "latency":
        for i in range(rounds):
            for n in random.sample(names, len(names)):
                p, _ = start(n, "cat")
                time.sleep(0.6)
                lines = sp.run([OUT + "/latency", "60"], capture_output=True, text=True, timeout=60).stdout.split()
                for x in lines:
                    add(n, "missed" if x == "missed" else "latency_ms", 1 if x == "missed" else float(x))
                stop(p)
    elif what == "speed":
        for i in range(rounds):
            for n in random.sample(names, len(names)):
                f = f"{OUT}/speed-{n}.json"
                if os.path.exists(f):
                    os.remove(f)
                p, _ = start(n, "python3", HERE + "/child.py", f, "20")
                end = time.time() + 60
                while not os.path.exists(f) and time.time() < end:
                    time.sleep(0.05)
                r = json.load(open(f))
                res[n]["grid"] = [r.pop("grid")]
                for k, v in r.items():
                    add(n, k + "_mb_s", v)
                add(n, "memory_after_mb", memory(p.pid)[0] if p.poll() is None else float("nan"))
                if i < 2:
                    time.sleep(7)  # Vein packs its history after five
                    add(n, "memory_later_mb", memory(p.pid)[0])
                stop(p)
    elif what == "tabs":
        # Instead of a shell, each tab gets a program that prints and then waits. Vein also starts the shell with
        # arguments, to ask it for its variables.
        os.environ["SHELL"] = OUT + "/lines"
        with open(OUT + "/lines", "w") as f:
            f.write("#!/bin/sh\n[ $# = 0 ] || exit 1\nseq -f 'The quick brown fox jumps over the lazy dog %06.0f while the shell scrolls by.' 10000\nexec sleep 60\n")
        os.chmod(OUT + "/lines", 0o755)
        keys = sp.Popen([ROOT + "/build/window/drive"], stdin=sp.PIPE, stdout=sp.PIPE, text=True)
        for i in range(rounds):
            for n in random.sample(names, len(names)):
                p = start(n)[0]
                for _ in range(9):
                    time.sleep(0.4)
                    print("key ctrl+shift+t", file=keys.stdin, flush=True)
                    keys.stdout.readline()
                time.sleep(1)
                tabs = len(open(f"/proc/{p.pid}/task/{p.pid}/children").read().split())
                if tabs != 10:
                    raise SystemExit(f"{n} has {tabs} tabs instead of 10")
                add(n, "tabs_mb", memory(p.pid)[0])
                time.sleep(7)
                add(n, "tabs_later_mb", memory(p.pid)[0])
                stop(p)
    hz = os.environ.get("VEIN_HZ", "60")
    json.dump(res, open(f"{OUT}/result-{what}-{hz}.json", "w"))
    for n in names:
        for k, v in res[n].items():
            if k == "grid":
                print(f"{n:10} {k:16} {v[0]}")
            elif k == "missed":
                print(f"{n:10} {k:16} {len(v)}")
            else:
                s = sorted(v)
                print(f"{n:10} {k:16} median {st.median(s):7.1f}   p95 {s[min(len(s) - 1, int(len(s) * .95))]:7.1f}   min {s[0]:7.1f}   n={len(s)}")


main()
