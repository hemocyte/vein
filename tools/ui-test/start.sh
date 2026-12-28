#!/bin/bash
# Checks which graphics drivers Vein loads at start. Run it like tabs.sh, on a computer with an
# Intel, AMD or Nvidia card.
set -u
root=$(cd "$(dirname "$0")/../.." && pwd); vein=$(realpath "${1:-$root/build/vein}")
out=$root/build/ui-test/start; rm -rf "$out"; mkdir -p "$out"
work=$(mktemp -d "$XDG_RUNTIME_DIR/work.XXX"); cd "$work" || exit 2
source "$root/tools/ui-test/lib.sh"
# Starts Vein with the variables in $@, and writes down the drivers it has loaded.
start() {
  rm -f "$work/env"
  env "$@" "$vein" -e sh -c "env > $work/env; sleep 9" 2> "$out/errors" & app=$!; sleep 1.2
  grep -oE 'lib(vulkan_[a-z]+|EGL|GL)[A-Za-z_]*' /proc/$app/maps 2>/dev/null | sort -u > "$out/drivers"
}
stop() { kill $app 2>/dev/null; wait $app 2>/dev/null; }
loaded() { grep -cE "$1" "$out/drivers"; }

start A=1
is "a driver is loaded" "$([ "$(loaded 'vulkan_(intel|radeon|nouveau)')" -gt 0 ] || grep -qi nvidia /proc/$app/maps && echo yes)" yes
is "OpenGL is not" "$(loaded 'libE?GL')" 0
is "the graphics library is inside Vein" "$(grep -c libwgpu /proc/$app/maps)" 0
is "nor drivers for other computers" "$(loaded 'vulkan_(asahi|freedreno|lvp|gfxstream|virtio)')" 0
old=$(cat /sys/bus/pci/devices/*/uevent | awk '/^PCI_CLASS=/ { card = /=3....$/ } card && /^PCI_ID=8086:(01|04|0A|0C|0D|0F|16|22)/' | wc -l)
is "Intel's older driver only for an older card" "$(loaded 'vulkan_intel_hasvk')" "$((old > 0))"
is "the window opened" "$([ -s "$work/env" ] && echo yes)" yes
is "programs in Vein don't get Vein's choice" "$(grep -cE 'VK_|NODEVICE_SELECT|ANV_DEBUG' "$work/env")" 0
is "nothing on standard error" "$(cat "$out/errors")" ""
stop
is "other libraries don't get Vein's font functions" "$(nm -D --defined-only "$vein" | grep -c ' Fc')" 0
is "Vein's copy of the shader is the one in \`ui\`" "$(python3 -c '
import sys
print(open(sys.argv[1], "rb").read().count(open(sys.argv[2], "rb").read()))' "$vein" "$root/ui_shader.wgsl")" 2
start VK_LOADER_DRIVERS_SELECT='*lvp*'
is "your own choice counts" "$(loaded 'vulkan_lvp')$(loaded 'vulkan_(intel|radeon|nouveau)')" 10
is "and programs still get it" "$(grep '^VK_' "$work/env")" "VK_LOADER_DRIVERS_SELECT=*lvp*"
stop
start LD_PRELOAD="$root/build/ui-test/wrong-driver.so"
is "a wrong guess finds no driver" "$(grep -c 'no Vulkan graphics adapter' "$out/errors")" 1
is "and still opens a window" "$([ -s "$work/env" ] && echo yes)" yes
is "with all drivers to choose from" "$([ "$(loaded vulkan_lvp)$(loaded 'vulkan_(intel|radeon|nouveau)')" != 00 ] && echo yes)" yes
stop
exec {DRIVE[1]}>&-
exit $failed
