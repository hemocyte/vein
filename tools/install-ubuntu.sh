#!/bin/bash
# Installs what Vein needs to open and measure a window on this machine.
# Usage: install-ubuntu.sh --simulate | sudo install-ubuntu.sh
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive NEEDRESTART_MODE=l
PKGS=(mesa-vulkan-drivers libvulkan-dev vulkan-tools alacritty foot
  libwayland-dev libxkbcommon-dev libxcb1-dev libxcb-randr0-dev
  libfreetype-dev libharfbuzz-dev libfontconfig-dev curl git
  fonts-dejavu-core fonts-dejavu-mono fonts-noto-color-emoji)
if [ "${1:-}" = "--simulate" ]; then exec apt-get -s install --no-install-recommends "${PKGS[@]}"; fi
: "${SUDO_USER:?run this with sudo}"
apt-get install -y --no-remove --no-install-recommends "${PKGS[@]}"
# Lets your user open the GPU's render device without root.
usermod -aG render "$SUDO_USER"
"$(dirname "$0")/install-wgpu-headers.sh"
