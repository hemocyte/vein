#!/bin/bash
# Runs window tests with build/vein, four at a time or JOBS, and prints what failed.
# Usage: tools/ui-test/all.sh [NAME...]   such as "tabs sidebar". Without names it runs all of them.
set -u
cd "$(dirname "$0")/../.."; tools/ui-test/build.sh || exit 2
[ $# -gt 0 ] || set -- $(cd tools/ui-test; ls *.sh | sed 's/\.sh$//' | grep -vxE 'all|build|lib|get-mutter')
export VEIN_SIZE=900x600 logs=$PWD/build/ui-test/logs; mkdir -p "$logs"
printf '%s\n' "$@" | xargs -P "${JOBS:-4}" -I{} bash -c '
  if tools/compositor.sh tools/ui-test/{}.sh > "$logs/{}" 2>&1; then echo "pass  {}"; else echo "FAIL  {}"; grep -v "^ok" "$logs/{}"; exit 1; fi'
