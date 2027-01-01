#!/bin/bash
# VEIN_HZ, VEIN_SIZE (such as 800x600) and VEIN_SCALE (such as 1.5) set the refresh rate, the window size and
# the scale of the screen.
# Starts a headless sway on the GPU, runs "$@" inside it, then stops it. Without a graphics card that you may
# use, or with VEIN_SOFTWARE=1, the processor draws for both sway and Vein.
T=${VEIN_TOOLS:-$HOME/.cache/vein-tools}
export XDG_RUNTIME_DIR=$(mktemp -d /run/user/$(id -u)/vein.XXX); chmod 700 "$XDG_RUNTIME_DIR"
# Vein keeps the pinned tabs here, so a test never touches the real ones. The user's settings don't count
# either. VEIN_CONFIG_HOME gives it others.
export XDG_STATE_HOME=$XDG_RUNTIME_DIR/state XDG_CONFIG_HOME=${VEIN_CONFIG_HOME:-$XDG_RUNTIME_DIR/config}
printf 'output HEADLESS-1 mode 1920x1080@%sHz scale %s\ndefault_border none\nxwayland disable\nseat * fallback true\n' "${VEIN_HZ:-60}" "${VEIN_SCALE:-1}" > "$XDG_RUNTIME_DIR/cfg"
if [ -n "${VEIN_SIZE:-}" ]; then
  printf 'for_window [title=".*"] floating enable, resize set %s, move position 0 0\n' "${VEIN_SIZE/x/ }" >> "$XDG_RUNTIME_DIR/cfg"
fi
L=$T/sway/usr/lib/x86_64-linux-gnu
card=/dev/dri/renderD128; draws=(WLR_RENDERER=gles2 WLR_RENDER_DRM_DEVICE=$card)
if [ -n "${VEIN_SOFTWARE:-}" ] || [ ! -w $card ]; then draws=(WLR_RENDERER=pixman); export VK_LOADER_DRIVERS_SELECT="*lvp*"; fi
env -u DISPLAY -u WAYLAND_DISPLAY LD_LIBRARY_PATH=$L WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 "${draws[@]}" \
  $T/sway/usr/bin/sway -c "$XDG_RUNTIME_DIR/cfg" > "$T/sway-run.log" 2>&1 & p=$!
trap 'kill $p 2>/dev/null; wait $p 2>/dev/null; rm -rf "$XDG_RUNTIME_DIR"' EXIT
for i in $(seq 50); do s=$(ls "$XDG_RUNTIME_DIR" | grep -E '^wayland-[0-9]+$' | head -1); [ -n "$s" ] && break; sleep 0.1; done
export WAYLAND_DISPLAY=$s SWAYSOCK=$(ls "$XDG_RUNTIME_DIR"/sway-ipc* 2>/dev/null | head -1) PATH="$PATH:$T/sway/usr/bin"; unset DISPLAY
"$@"
