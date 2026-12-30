#!/bin/bash
# Compares Vein with Alacritty and foot in a virtual display. Usage: scripts/bench.sh start|latency|speed ROUNDS [NAMES]
# VEIN_HZ sets the refresh rate of that display, 60 by default.
set -euo pipefail
cd "$(dirname "$0")/.."
bash scripts/lib/build-latency.sh
exec bash scripts/compositor.sh python3 bench/run.py "$@"
