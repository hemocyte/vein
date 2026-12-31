#!/usr/bin/env python3
"""Checks that every file with the version of Vein has the same one, and every file with that of Blood too.

    scripts/check-version.py          fails if they differ
    scripts/check-version.py v0.1.0   also if Vein's isn't this one
"""
import json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MANIFEST = ROOT / ".release-please-manifest.json"


def found(pattern, *paths):
    return {str(p.relative_to(ROOT)): (re.search(pattern, p.read_text()) or [None, None])[1] for p in paths}


# release-please only changes a line with this comment.
vein = found(r'(?m)(?:version: |VERSION: str = )"(.*?)" // x-release-please-version$',
             ROOT / "packages/vein/args.blood", *sorted(ROOT.glob("packages/*/package.blood")))
# And every version in such a block of these files.
for name in ("README.md", "docs/site/install.md"):
    blocks = "".join(re.findall(r"(?s)x-release-please-start-version(.*?)x-release-please-end", (ROOT / name).read_text()))
    vein |= {f"{name}, version {i}": x for i, x in enumerate(re.findall(r"\d+\.\d+\.\d+", blocks) or [None], 1)}
# This has the last release, so it's empty before the first.
if released := json.loads(MANIFEST.read_text()).get("."):
    vein[MANIFEST.name] = released
if len(sys.argv) > 1:
    vein["the tag"] = sys.argv[1].removeprefix("v")
blood = found(r'(?m)^(?: *toolchain: "|BLOOD_VERSION=)([\d.]+)', ROOT / "workspace.blood", ROOT / "scripts/toolchain.sh")
wrong = [f"{path} has {version or 'no version'}" for versions in (vein, blood) if len(set(versions.values())) != 1 or None in versions.values()
         for path, version in versions.items()]
print(*wrong or [f"Vein {vein['packages/vein/package.blood']} in {len(vein)} places, and Blood {blood['workspace.blood']} in {len(blood)}"], sep="\n")
sys.exit(1 if wrong else 0)
