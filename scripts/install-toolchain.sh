#!/bin/bash
# Downloads the version of Blood that Vein needs, checks it, and unpacks it into ~/.cache/vein-tools/blood, or
# $VEIN_TOOLS/blood. All checkouts share that folder. Does nothing when that version is already there.
set -euo pipefail
cd "$(dirname "$0")/.."
BLOOD_MAY_BE_MISSING=1 . scripts/toolchain.sh
if [ -n "$BLOOD" ]; then echo "Blood $BLOOD_VERSION is in $(dirname "$BLOOD")"; exit; fi
mkdir -p "$(dirname "$BLOOD_HOME")"
new=$(mktemp -d "$BLOOD_HOME.XXXXXX"); trap 'chmod -R u+w "$new"; rm -rf "$new"' EXIT
mkdir "$new/blood"
curl -fsSL --retry 3 -o "$new/archive" "https://github.com/anomalyco/blood/releases/download/v$BLOOD_VERSION/blood-$BLOOD_VERSION-$BLOOD_SYSTEM.tar.gz"
[ "$(sha256_of "$new/archive")" = $BLOOD_ARCHIVE_SHA256 ] || { echo "The archive of Blood $BLOOD_VERSION isn't the one that scripts/toolchain.sh names" >&2; exit 1; }
tar -xzf "$new/archive" -C "$new/blood" 2> "$new/said" || { cat "$new/said" >&2; exit 1; }
[ "$(sha256_of "$new/blood/blood")" = $BLOOD_SHA256 ] || { echo "The compiler in the archive isn't the one that scripts/toolchain.sh names" >&2; exit 1; }
[ ! -e "$BLOOD_HOME" ] || { chmod -R u+w "$BLOOD_HOME"; rm -rf "$BLOOD_HOME"; }   # half of one, or a changed one
mv "$new/blood" "$BLOOD_HOME"
echo "Blood $BLOOD_VERSION is in $BLOOD_HOME"
