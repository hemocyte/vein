#!/bin/bash
# Installs what scripts/check.py --quick needs on a computer of GitHub with Ubuntu. Not for your own.
set -euo pipefail
cd "$(dirname "$0")/../.."
sudo apt-get update -q
sudo scripts/install-ubuntu.sh
scripts/install-toolchain.sh
clang --version   # Vein needs Clang 19 or newer
# scripts/compositor.sh uses the unpacked sway. Installing it as well brings the libraries it needs.
sudo apt-get install -y -q --no-install-recommends sway grim jq fonts-liberation
sudo install -d -m 700 -o "$USER" "/run/user/$(id -u)"
scripts/setup.sh
