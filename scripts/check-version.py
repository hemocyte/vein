#!/usr/bin/env python3
"""Checks that every file with the version of Vein has the same one, and every file with that of Blood too.

    scripts/check-version.py          fails if they differ
    scripts/check-version.py v0.1.0   also if Vein's isn't this one
"""
import pathlib, re, sys, tomllib

ROOT = pathlib.Path(__file__).resolve().parent.parent
VERSION = r"\d+\.\d+\.\d+(?:-[a-z]+\.\d+)?"


def found(pattern, *paths):
    return {str(p.relative_to(ROOT)): (re.search(pattern, p.read_text()) or [None, None])[1] for p in paths}


vein, stable = {}, {}
for entry in tomllib.loads((ROOT / "birgus.toml").read_text())["files"]:
    before, after = map(re.escape, entry["text"].split("{version}"))
    places = stable if entry.get("stable") else vein
    places |= found(f"{before}({VERSION}){after}", *sorted(ROOT.glob(entry["path"])))
# In a prerelease, a file for stable releases still has the last stable version.
if "-" not in (vein["packages/vein/package.blood"] or ""):
    vein |= stable
if len(sys.argv) > 1:
    vein["the tag"] = sys.argv[1].removeprefix("v")
blood = found(r'(?m)^(?: *toolchain: "|BLOOD_VERSION=)([\d.]+)', ROOT / "workspace.blood", ROOT / "scripts/toolchain.sh")
wrong = [f"{path} has {version or 'no version'}" for versions in (vein, blood) if len(set(versions.values())) != 1 or None in versions.values()
         for path, version in versions.items()]
print(*wrong or [f"Vein {vein['packages/vein/package.blood']} in {len(vein)} places, and Blood {blood['workspace.blood']} in {len(blood)}"], sep="\n")
sys.exit(1 if wrong else 0)
