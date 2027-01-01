#!/bin/bash
# Compares Vein with Alacritty and foot in a virtual display, with the same font and as many rows and columns.
# Usage: scripts/bench.sh start|latency|speed|tabs ROUNDS [NAMES]   `tabs` is only for Vein
# VEIN_HZ sets the refresh rate of that display, 60 by default. VEIN_BUSY=1 keeps one core busy, and VEIN_BUSY=0
# doesn't. By default only the start has one.
set -euo pipefail
cd "$(dirname "$0")/.."
bash scripts/lib/build-latency.sh
if [ "$1" = tabs ]; then bash scripts/lib/build-driver.sh; fi
export VEIN_CONFIG_HOME=${VEIN_CONFIG_HOME:-$PWD/bench}
exec bash scripts/compositor.sh python3 bench/run.py "$@"
