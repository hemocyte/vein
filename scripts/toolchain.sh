# The version of Blood that Vein is built with, and the checksums of its archives and programs. Other scripts
# source this one. It sets BLOOD to the compiler, and stops when that isn't there or is another one.
#
# workspace.blood names the same version, and scripts/check-version.py compares the two.
BLOOD_VERSION=0.0.30
case "$(uname -s)/$(uname -m)" in
  Linux/x86_64)
    BLOOD_SYSTEM=linux-x86_64
    BLOOD_ARCHIVE_SHA256=634709a5df3dcea0b6922ad6d48c426cfe92987f1457c4a13e678ab4915cf1ab
    BLOOD_SHA256=40aa10632fa7fbcbbbd40fef9c830db6f9e4e7b67546ec5d76a7f82db5a077d4 ;;
  Darwin/arm64)
    BLOOD_SYSTEM=macos-arm64
    BLOOD_ARCHIVE_SHA256=302e8fa1c7cdf15822870f8c4577eb7fd1f4796f06beedba6f545f2ac55007ed
    BLOOD_SHA256=f2e9986967b3ada0822e812c0e2bb3642258170ad10f06b35ed996df7ad625c8 ;;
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
