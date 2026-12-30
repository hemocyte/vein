#!/usr/bin/env python3
"""Checks that every file with the version of Vein has the same one, and every file with that of Blood too."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def found(pattern, *paths):
    return {str(p.relative_to(ROOT)): (re.search(pattern, p.read_text()) or [None, None])[1] for p in paths}


vein = found(r'(?:version: |VERSION: str = )"(.*?)"', ROOT / "src/package.blood", ROOT / "src/args.blood", *sorted(ROOT.glob("libs/*/package.blood")))
blood = found(r'(?m)^(?: *toolchain: "|BLOOD_VERSION=)([\d.]+)', ROOT / "workspace.blood", ROOT / "scripts/toolchain.sh")
wrong = [f"{path} has {version or 'no version'}" for versions in (vein, blood) if len(set(versions.values())) != 1 or None in versions.values()
         for path, version in versions.items()]
print(*wrong or [f"Vein {vein['src/package.blood']} in {len(vein)} files, and Blood {blood['workspace.blood']} in {len(blood)}"], sep="\n")
sys.exit(1 if wrong else 0)
