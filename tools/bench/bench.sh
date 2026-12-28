#!/bin/bash
# Compares Vein with Alacritty and foot in a virtual display. Usage: tools/bench/bench.sh start|latency|speed ROUNDS [NAMES]
# VEIN_HZ sets the refresh rate of that display, 60 by default.
set -euo pipefail
cd "$(dirname "$0")/../.."
bash tools/bench/build.sh
exec bash tools/compositor.sh python3 tools/bench/run.py "$@"
