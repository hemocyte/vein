#!/usr/bin/env python3
"""Checks that Vein didn't get slower or larger. Takes about a minute.

    scripts/bench-check.py             against bench/baseline.json
    scripts/bench-check.py --vs PATH   against another Vein, in turns with it
    scripts/bench-check.py --update    writes bench/baseline.json

The same program varies between runs, so the limits for the baseline are wide. --vs finds smaller differences.
The baseline only counts on the computer it was made on. Elsewhere this ends with status 77.
"""
import argparse, json, os, pathlib, platform, statistics, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BASELINE = ROOT / "bench/baseline.json"
VEIN = ROOT / "build/vein"
CARD = "/dev/dri/renderD128"
RUNS = (("start", 20), ("latency", 2), ("speed", 2))
# How much worse a number may be, in percent: against the baseline, and against another Vein in the same runs.
LIMITS = {"start_ms": (20, 10), "latency_ms": (20, 10), "memory_mb": (10, 5), "gpu_mb": (3, 3), "memory_after_mb": (15, 10), "program_mb": (3, 3)}
SPEED_LIMIT = (20, 12)


def computer():
    model = next((x.split(":")[1].strip() for x in open("/proc/cpuinfo") if x.startswith("model name")), "")
    return f"{model}, {platform.freedesktop_os_release()['PRETTY_NAME'].rsplit('.', 1)[0]}"


def typical(name, values):
    """The median. A start ends on one frame of the screen or the next, 7 ms later, and about half of them do
    either, so its median jumps between the two for the same program. A quarter from the fastest it doesn't."""
    return round(statistics.quantiles(values, n=4)[0] if name == "start_ms" else statistics.median(values), 2)


def measure(programs):
    """The typical value of every number, for each program."""
    names = ",".join("vein" if name == "vein" else f"{name}={path}" for name, path in programs.items())
    found = {name: {"program_mb": os.path.getsize(path) / 1e6} for name, path in programs.items()}
    for what, rounds in RUNS:
        subprocess.run(["scripts/bench.sh", what, str(rounds), names], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        result = json.loads((ROOT / f"build/bench/result-{what}-{os.environ.get('VEIN_HZ', '60')}.json").read_text())
        for name in programs:
            numbers = {k: v for k, v in result[name].items() if k not in ("grid", "missed")}
            found[name] |= {k: typical(k, v) for k, v in numbers.items()}
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--vs", metavar="PATH", type=pathlib.Path)
    parser.add_argument("--update", action="store_true")
    options = parser.parse_args()
    if not VEIN.exists():
        sys.exit("There is no build/vein. Run scripts/build.sh first")
    if not os.access(CARD, os.W_OK):
        print("skip  the benchmark, because it needs a graphics card that you may use")
        return 77
    baseline = json.loads(BASELINE.read_text()) if BASELINE.exists() else {}
    if not options.vs and not options.update and baseline.get("computer") != computer():
        print(f"skip  the benchmark, because bench/baseline.json is from another computer: {baseline.get('computer')}")
        return 77
    found = measure({"vein": VEIN} | ({"other": options.vs.resolve()} if options.vs else {}))
    if options.update:
        BASELINE.write_text(json.dumps({"computer": computer(), "numbers": found["vein"]}, indent=2) + "\n")
    before = found["other"] if options.vs else baseline.get("numbers", found["vein"])
    worse = 0
    for name, now in found["vein"].items():
        if name not in before:
            continue
        faster_is_more = name.endswith("_mb_s")
        limit = (SPEED_LIMIT if faster_is_more else LIMITS[name])[bool(options.vs)]
        change = (now / before[name] - 1) * 100 if before[name] else 0
        bad = (-change if faster_is_more else change) > limit
        worse += bad and not options.update
        print(f"{'WORSE' if bad else 'ok':5} {name:16} {before[name]:8.2f} -> {now:8.2f}   {change:+6.1f}%, limit {'-' if faster_is_more else '+'}{limit}%")
    return 1 if worse else 0


sys.exit(main())
