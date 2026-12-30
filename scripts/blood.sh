#!/bin/bash
# Runs the pinned Blood with the C compiler that Vein needs, such as `scripts/blood.sh check`.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/scripts/toolchain.sh"
if [ "$(uname)" = Linux ]; then export BLOOD_CC=${BLOOD_CC:-$root/scripts/lib/clang}; fi
exec "$BLOOD" "$@"
