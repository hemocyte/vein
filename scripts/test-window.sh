#!/bin/bash
# Runs the window tests in tests/window, four at a time or JOBS, and prints what failed. A test that
# measures time runs alone after the others. One that this computer can't run is skipped.
#
#   scripts/test-window.sh                     all of them, also gnome.py
#   scripts/test-window.sh tabs sidebar        some of them
#   scripts/test-window.sh --vein PATH tabs    with another Vein than build/vein
#
# It ends with status 77 when nothing failed and nothing ran.
set -u
cd "$(dirname "$0")/.."
vein=$PWD/build/vein
if [ "${1:-}" = --vein ]; then vein=$(realpath "${2:?which Vein?}") || exit 2; shift 2; fi
[ $# -gt 0 ] || set -- $(cd tests/window; ls *.sh gnome.py | sed 's/\..*$//' | grep -vx lib)
tools=${VEIN_TOOLS:-$HOME/.cache/vein-tools}
if [ ! -x "$tools/sway/usr/bin/sway" ]; then echo "skip  all window tests, because sway isn't there. Run scripts/setup.sh first"; exit 77; fi
[ -x "$vein" ] || { echo "There is no $vein. Run scripts/build.sh first" >&2; exit 2; }
scripts/lib/build-driver.sh || exit 2

together=(); alone=(); gnome=
for name in "$@"; do
  case $name in
    gnome) gnome=yes ;;
    redraws) alone+=("$name") ;;
    start) if [ -z "${VEIN_SOFTWARE:-}" ] && [ -w /dev/dri/renderD128 ]; then together+=("$name"); else echo "skip  start, because it needs a graphics card that you may use"; fi ;;
    *) [ -f "tests/window/$name.sh" ] || { echo "There is no window test called $name" >&2; exit 2; }; together+=("$name") ;;
  esac
done

export VEIN_SIZE=900x600 vein logs=$PWD/build/window/logs; mkdir -p "$logs"
report() { if [ "$2" = 0 ]; then echo "pass  $1"; else echo "FAIL  $1"; grep -v '^ok' "$logs/$1"; return 1; fi; }
one() { scripts/compositor.sh "tests/window/$1.sh" "$vein" > "$logs/$1" 2>&1; report "$1" $?; }
export -f report one
failed=0; ran=$((${#together[@]} + ${#alone[@]}))
if [ ${#together[@]} -gt 0 ]; then printf '%s\n' "${together[@]}" | xargs -P "${JOBS:-4}" -I{} bash -c 'one {}' || failed=1; fi
for name in ${alone[@]+"${alone[@]}"}; do one "$name" || failed=1; done
if [ -n "$gnome" ]; then
  if [ ! -x "$tools/mutter/usr/bin/mutter" ]; then echo "skip  gnome, because its window manager isn't there. Run scripts/setup.sh --gnome first"
  elif ! python3 -c 'import gi' 2> /dev/null; then echo "skip  gnome, because it needs python3-gi"
  else ran=$((ran + 1)); scripts/mutter.sh tests/window/gnome.py "$vein" > "$logs/gnome" 2>&1; report gnome $? || failed=1; fi
fi
[ $failed = 0 ] || exit 1
[ $ran -gt 0 ] || exit 77
