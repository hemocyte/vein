#!/bin/bash
# Checks that a Vein built here also starts on Ubuntu 24.04, which has glibc 2.39. A program that needs
# anything newer doesn't start there at all. Usage: scripts/check-glibc.sh [program]
set -euo pipefail
vein=$(realpath "${1:-$(dirname "$0")/../build/vein}"); newest=2.39
needs=$(objdump -p "$vein" | awk '/^Version References:/ { on = 1 } on && $4 ~ /^GLIBC_/ { print $4 }' | sort -Vu)
[ -n "$needs" ] || { echo "FAIL  $vein names no version of glibc" >&2; exit 1; }
failed=0
for need in $needs; do
  case $need in
    GLIBC_ABI_DT_RELR) continue ;;   # in glibc since 2.36
    GLIBC_[0-9]*) if printf '%s\n' "${need#GLIBC_}" "$newest" | sort -VC; then continue; fi ;;
  esac
  failed=1
  echo "FAIL  Vein needs $need, and Ubuntu 24.04 has glibc $newest. It is for:" $(objdump -T "$vein" | awk -v need="$need" 'index($0, "(" need ")") { print $NF }') >&2
done
[ $failed = 1 ] || echo "ok    Vein needs no newer glibc than $newest"
exit $failed
