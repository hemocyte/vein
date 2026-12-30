# The version of Blood that Vein is built with, and the checksums of its archives and programs. Other scripts
# source this one. It sets BLOOD to the compiler, and stops when that isn't there or is another one.
#
# workspace.blood names the same version, and scripts/check-version.py compares the two.
BLOOD_VERSION=0.0.25
case "$(uname -s)/$(uname -m)" in
  Linux/x86_64)
    BLOOD_SYSTEM=linux-x86_64
    BLOOD_ARCHIVE_SHA256=0c5e90877eda2a174500dbe02f37b35b0c5e771a7e60919b3eb42cb517fd7e84
    BLOOD_SHA256=1b4f8035447afe307ce1c48239579948ddab8b0014e09f44661e7eafd63192de ;;
  Darwin/arm64)
    BLOOD_SYSTEM=macos-arm64
    BLOOD_ARCHIVE_SHA256=d480f13c805a11a829297fd5dcc9cb0cef71fbcbbacae87725dd3edaabdbe566
    BLOOD_SHA256=50913458f1b8177e8a094bb49efec55f5c7d13c6fedd06feef828207a2eba1c6 ;;
  *) echo "Vein needs Linux on x86-64 or a Mac with Apple Silicon" >&2; exit 1 ;;
esac

sha256_of() { if command -v sha256sum > /dev/null; then sha256sum "$1"; else shasum -a 256 "$1"; fi | cut -d' ' -f1; }

# scripts/install-toolchain.sh puts it in the first folder, which all checkouts share, and Blood's own
# installer in the second.
BLOOD_HOME=${VEIN_TOOLS:-$HOME/.cache/vein-tools}/blood/$BLOOD_VERSION
if [ -z "${BLOOD:-}" ]; then
  for BLOOD in "$BLOOD_HOME/blood" "$HOME/.blood/toolchains/v$BLOOD_VERSION/blood"; do
    if [ -x "$BLOOD" ] && [ "$(sha256_of "$BLOOD")" = $BLOOD_SHA256 ]; then break; fi
    BLOOD=
  done
fi
if [ -z "$BLOOD" ] && [ -z "${BLOOD_MAY_BE_MISSING:-}" ]; then
  echo "Blood $BLOOD_VERSION isn't here. Run scripts/install-toolchain.sh first" >&2; exit 1
fi
