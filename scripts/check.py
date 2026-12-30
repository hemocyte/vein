#!/usr/bin/env python3
"""Runs every check from a clean checkout, and ends with a summary.

    scripts/check.py           everything
    scripts/check.py --quick   for daily work, and what GitHub runs: only a few of the window tests

A step that this computer can't do is skipped, and the summary names it. The full output is in build/log.
VEIN_SOFTWARE=1 lets the processor draw in the window tests.
"""
import argparse, os, pathlib, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parent.parent
LOG = ROOT / "build/log"
LINUX = sys.platform == "linux"
# The exit status of a step that did nothing, because something isn't there.
SKIPPED = 77
QUICK = ("tabs", "sidebar", "closing", "names", "dragging", "config")
# These also look different with the window buttons that Vein draws itself.
WITH_BUTTONS = ("sidebar", "dragging", "names", "info", "changed")
results = []


def step(name, *command, **env):
    """Runs one command and prints the end of what it wrote. Whether it worked."""
    start = time.monotonic()
    done = subprocess.run(command, cwd=ROOT, env={**os.environ, **env}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    (LOG / f"{name.replace(' ', '-')}.txt").write_text(done.stdout)
    lines = [x for x in done.stdout.splitlines() if x.strip()]
    result = {0: "ok", SKIPPED: "skipped"}.get(done.returncode, "FAILED")
    kept = lines[-60:] if result == "FAILED" else [x for x in lines if x.startswith("skip ")] or lines[-1:]
    print(f"{result:7} {name} ({time.monotonic() - start:.0f} s)", *kept, sep="\n         ", flush=True)
    results.append((name, result))
    return result != "FAILED"


def together(*steps):
    """Runs steps next to each other. Whether all of them worked."""
    with ThreadPoolExecutor() as pool:
        return all(list(pool.map(lambda s: step(*s), steps)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--quick", action="store_true")
    options = parser.parse_args()
    if subprocess.run(["scripts/blood.sh", "--version"], cwd=ROOT, stdout=subprocess.DEVNULL).returncode != 0:
        return 1
    LOG.mkdir(parents=True, exist_ok=True)
    # The first one downloads the packages, and the others would do that at the same time.
    built = step("packages", "scripts/blood.sh", "pkg", "fetch") and together(
        ("version", "scripts/check-version.py"),
        ("style", "scripts/style-lint.sh"),
        ("tests", "scripts/test.sh"),
        ("build", "scripts/build.sh"),
    )
    # Not next to the tests. With an empty cache Blood stops the older one of `check` and `test`.
    step("types", "scripts/blood.sh", "check")
    step("lint", "scripts/blood.sh", "lint")
    if LINUX and dict(results).get("build") == "ok":
        step("glibc", "scripts/check-glibc.sh")
        if options.quick:
            step("window", "scripts/test-window.sh", *QUICK)
        else:
            step("window", "scripts/test-window.sh")
            step("window with buttons", "scripts/test-window.sh", *WITH_BUTTONS, VEIN_OWN_BUTTONS="1")
    named = lambda wanted: [name for name, result in results if result == wanted]
    failed, skipped = named("FAILED"), named("skipped")
    print(f"\n{len(named('ok'))} of {len(results)} steps passed" + (f". Skipped: {', '.join(skipped)}" if skipped else "")
          + (f". Failed: {', '.join(failed)}" if failed else ""))
    return 1 if failed else 0


sys.exit(main())
