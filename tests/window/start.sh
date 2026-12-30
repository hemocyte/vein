#!/bin/bash
# Checks which graphics drivers Vein loads at start. Run it like tabs.sh, on a computer with an
# Intel, AMD or Nvidia card.
source "$(dirname "$0")/lib.sh"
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
is "wgpu-native is not needed" "$(grep -c libwgpu /proc/$app/maps)" 0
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
print(open(sys.argv[1], "rb").read().count(open(sys.argv[2], "rb").read()))' "$vein" "$root/packages/vein_host/ui_shader.wgsl")" 2
start VK_LOADER_DRIVERS_SELECT='*lvp*'
is "your own choice counts" "$(loaded 'vulkan_lvp')$(loaded 'vulkan_(intel|radeon|nouveau)')" 10
is "and programs still get it" "$(grep '^VK_' "$work/env")" "VK_LOADER_DRIVERS_SELECT=*lvp*"
stop
start LD_PRELOAD="$root/build/window/wrong-driver.so"
is "a wrong guess finds no driver" "$(grep -c 'no Vulkan graphics adapter' "$out/errors")" 1
is "and still opens a window" "$([ -s "$work/env" ] && echo yes)" yes
is "with all drivers to choose from" "$([ "$(loaded vulkan_lvp)$(loaded 'vulkan_(intel|radeon|nouveau)')" != 00 ] && echo yes)" yes
stop

# Without the shaders that the driver keeps, two threads make the pipelines. The picture has to be the same.
export MESA_SHADER_CACHE_DIR=$work/shaders; mkdir -p "$work/conf/vein"; echo 'cursor_blink = false' > "$work/conf/vein/config.toml"
for shaders in new kept; do
  XDG_CONFIG_HOME=$work/conf "$vein" -e sh -c "ls --color=always -la /usr; printf '\\e[4;31mred\\e[0m 中 🙂'; sleep 9" 2> "$out/errors" & app=$!; opened; sleep 1
  shot "$shaders"; is "with $shaders shaders nothing is on standard error" "$(cat "$out/errors")" ""; stop
done
is "and the picture is the same" "$(cmp "$out/new.png" "$out/kept.png" && echo yes)" yes
is "and shows the text" "$([ "$(wc -c < "$out/new.png")" -gt 9000 ] && echo yes)" yes
unset MESA_SHADER_CACHE_DIR

# The shell starts before the window and before the graphics drivers, so nothing of theirs may reach it.
cat > shell <<END
#!/bin/bash
echo \$\$ > $work/pid
env > $work/env
for f in /proc/\$\$/fd/*; do readlink \$f; done | grep -v -e /dev/pts/ -e "$work/shell" > $work/files
sleep 9
END
rm -f "$work/env"
"$vein" 2> "$out/errors" & app=$!; opened
is "one shell starts" "$(shells)" 1
# What this script has open, everything that it starts gets.
is "it gets no file of Vein" "$(grep -vxF "$(for f in /proc/$$/fd/*; do readlink "$f"; done)" "$work/files")" ""
is "nor Vein's choice of drivers" "$(grep -cE 'VK_|NODEVICE_SELECT|ANV_DEBUG' "$work/env")" 0
is "and is told the terminal" "$(grep -cE '^(TERM_PROGRAM=vein|TERM=)' "$work/env")" 2
is "nothing on standard error" "$(cat "$out/errors")" ""
stop
rm -f "$work/pid" "$work/env"
env -u WAYLAND_DISPLAY -u DISPLAY "$vein" 2> "$out/errors"
is "without a desktop Vein ends" $? 1
is "the shell had started" "$([ -s "$work/pid" ] && echo yes)" yes
is "and is gone" "$(kill -0 "$(cat "$work/pid")" 2>&1 | grep -c 'No such process')" 1
env -u WAYLAND_DISPLAY -u DISPLAY "$vein" -e touch "$work/ran" 2> "$out/errors"
is "a command doesn't run without a window" "$([ -e "$work/ran" ] || echo no)" no
exec {DRIVE[1]}>&-
exit $failed
