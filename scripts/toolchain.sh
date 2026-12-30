# The version of Blood that Vein is built with, and the checksums of its archives and programs. Other scripts
# source this one. It sets BLOOD to the compiler, and stops when that isn't there or is another one.
#
# workspace.blood names the same version, and scripts/check-version.py compares the two.
BLOOD_VERSION=0.0.28
case "$(uname -s)/$(uname -m)" in
  Linux/x86_64)
    BLOOD_SYSTEM=linux-x86_64
    BLOOD_ARCHIVE_SHA256=6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b
    BLOOD_SHA256=988ce52183d0709b86602a9cc49d8a83282b25a636c196c384806868568cba10 ;;
  Darwin/arm64)
    BLOOD_SYSTEM=macos-arm64
    BLOOD_ARCHIVE_SHA256=67037f4b13d6e8eacfd9f320dac2a02f9f6fe393263bed06d02ba281db2d9ee1
    BLOOD_SHA256=b08e3888f5d24aa9f7974c3585361fc6866b51a3793bbb1fc89dbab342969eef ;;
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
