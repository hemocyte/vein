"""Compares terminals inside the virtual display. Started by scripts/bench.sh.

A name such as `old=/path/to/vein` measures another Vein under that name.
"""
import json, os, re, statistics as st, subprocess as sp, sys, threading, time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "build/bench")
HERE = os.path.join(ROOT, "bench")
# Default settings, apart from font sizes that give each terminal about the same number of rows.
TERMINALS = {
    "vein": [ROOT + "/build/vein", "-e"],
    "alacritty": ["alacritty", "--config-file", "/dev/null", "-e"],
    "foot": ["foot", "--config=/dev/null", "--font=monospace:size=11"],
}
mapped = []


def listen():
    p = sp.Popen(["swaymsg", "-r", "-m", "-t", "subscribe", '["window"]'], stdout=sp.PIPE, text=True)
    for line in p.stdout:
        t = time.perf_counter()
        if '"change": "new"' in line or '"change":"new"' in line:
            mapped.append(t)


def start(name, *cmd):
    seen = len(mapped)
    t = time.perf_counter()
    p = sp.Popen(TERMINALS[name] + list(cmd), stdout=sp.DEVNULL, stderr=sp.DEVNULL)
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
            TERMINALS[names[i]] = [program, "-e"]
    threading.Thread(target=listen, daemon=True).start()
    time.sleep(0.3)
    res = {n: {} for n in names}
    add = lambda n, k, v: res[n].setdefault(k, []).append(v)
    if what == "start":
        for n in names:
            stop(start(n, "sleep", "30")[0])  # fills the caches
        for i in range(rounds):
            for n in names[i % len(names):] + names[:i % len(names)]:
                p, ms = start(n, "sleep", "30")
                add(n, "start_ms", ms)
                if i < 3:
                    time.sleep(0.6)
                    pss, gpu = memory(p.pid)
                    add(n, "memory_mb", pss)
                    add(n, "gpu_mb", gpu)
                stop(p)
    elif what == "latency":
        for i in range(rounds):
            for n in names[i % len(names):] + names[:i % len(names)]:
                p, _ = start(n, "cat")
                time.sleep(0.6)
                lines = sp.run([OUT + "/latency", "60"], capture_output=True, text=True, timeout=60).stdout.split()
                for x in lines:
                    add(n, "missed" if x == "missed" else "latency_ms", 1 if x == "missed" else float(x))
                stop(p)
    elif what == "speed":
        for i in range(rounds):
            for n in names[i % len(names):] + names[:i % len(names)]:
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
