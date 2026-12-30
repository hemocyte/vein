#!/bin/bash
# Starts GNOME's window manager without a screen, runs "$@" inside it, then stops it. `scripts/setup.sh --gnome`
# gets it. There is no GNOME Shell, so no top bar and no dock.
T=${VEIN_TOOLS:-$HOME/.cache/vein-tools}; M=$T/mutter
if [ -z "${IN_MUTTER_BUS:-}" ]; then
  export XDG_RUNTIME_DIR=$(mktemp -d /run/user/$(id -u)/vein.XXX); chmod 700 "$XDG_RUNTIME_DIR"
  export IN_MUTTER_BUS=1 XDG_STATE_HOME=$XDG_RUNTIME_DIR/state XDG_CONFIG_HOME=$XDG_RUNTIME_DIR/config XDG_CACHE_HOME=$XDG_RUNTIME_DIR/cache
  env -u DISPLAY -u WAYLAND_DISPLAY -u DBUS_SESSION_BUS_ADDRESS dbus-run-session -- "$0" "$@"; r=$?
  rm -rf "$XDG_RUNTIME_DIR"; exit $r
fi
S=$XDG_RUNTIME_DIR/data/glib-2.0/schemas; mkdir -p "$S"
cp /usr/share/glib-2.0/schemas/*.xml /usr/share/glib-2.0/schemas/*.override $M/usr/share/glib-2.0/schemas/* "$S" 2>/dev/null; glib-compile-schemas "$S" 2>/dev/null
L=$M/usr/lib/x86_64-linux-gnu
GSETTINGS_BACKEND=memory XDG_DATA_DIRS=$XDG_RUNTIME_DIR/data:$M/usr/share:/usr/share LD_LIBRARY_PATH=$L:$L/mutter-18 \
  $M/usr/bin/mutter --headless --wayland --no-x11 --mutter-plugin=$L/mutter-18/plugins/libdefault.so --virtual-monitor 1920x1080@60 > "$T/mutter-run.log" 2>&1 & p=$!
for i in $(seq 80); do s=$(ls "$XDG_RUNTIME_DIR" | grep -E '^wayland-[0-9]+$' | head -1); [ -n "$s" ] && break; sleep 0.1; done
export WAYLAND_DISPLAY=$s; sleep 0.5
"$@"; r=$?
kill $p 2>/dev/null; wait $p 2>/dev/null; exit $r
