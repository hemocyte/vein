#!/bin/bash
# Checks the rules of this project that Blood has no lint for.
set -uo pipefail
cd "$(dirname "$0")/.."
failed=0
fail() { echo "FAIL  $1" >&2; failed=1; }

# Blood lets a package without rights ask its callers for them. `packages/layout` only calculates, and
# `packages/project` and `packages/saved_tabs` only use files, so they may not ask for more than that.
asks() { grep -nE '\bneeds \{|\bextern service\b|\bprovide \{' "$@" /dev/null; }
while read -r line; do fail "$line: packages/layout may not ask for anything"; done < <(asks $(ls packages/layout/*.blood | grep -v _tests))
for name in project saved_tabs; do
    while read -r line; do fail "$line: packages/$name may only ask for std.sys.Fs"; done < <(asks $(ls packages/$name/*.blood | grep -v _tests) | grep -v 'needs { std\.sys\.Fs }')
done

# A longer file does more than one thing. Split it by what its parts do.
MOST_LINES=800
while read -r lines file; do
    [ "$lines" -le $MOST_LINES ] || fail "$file: $lines lines, and at most $MOST_LINES are allowed"
done < <(git ls-files -z --cached --others --exclude-standard -- '*.blood' '*.c' '*.h' '*.py' '*.sh' ':(glob)scripts/*' | while IFS= read -r -d '' f; do [ -f "$f" ] && echo "$(wc -l < "$f") $f"; done)

[ $failed = 0 ] && echo "ok    the style rules hold"
exit $failed
