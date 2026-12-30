#!/usr/bin/env python3
"""Checks that the title of a pull request is a conventional commit, like "fix: ...".

It becomes the commit message on main.
"""
import re, sys

TYPES = "feat fix perf refactor docs test build ci chore revert style".split()

title = sys.argv[1]
if not re.fullmatch(rf"({'|'.join(TYPES)})(\([\w./-]+\))?!?: \S.*", title):
    sys.exit(f"check-title: {title!r} isn't a conventional commit. It has to start with one of these, then a colon and a space:\n"
             f"{', '.join(TYPES)}\nFor example: fix: keep the focus after a drag. A `!` before the colon marks a breaking change.")
print("ok")
