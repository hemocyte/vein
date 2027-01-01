#!/bin/sh
# Installs Vein from its releases on GitHub, after it checked the SHA-256 of the download:
#
#   curl -fsSL https://hemocyte.github.io/vein/install.sh | sh
#
# Everything goes into ~/.local, for you alone. This never uses sudo. If something is missing that only root can
# change, it prints the command for it.
set -eu

name=Vein
program=vein
platforms="linux-x64"
releases=https://github.com/hemocyte/$program/releases
pages=https://hemocyte.github.io/$program
# What Vein needs on Ubuntu. Its own scripts/install.sh looks for the fonts.
libraries="mesa-vulkan-drivers libvulkan1 libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 libharfbuzz0b libfontconfig1 libfreetype6"

usage() {
  cat <<END
usage: install.sh [--version VERSION]

Installs $name from $releases

  --version VERSION   this version, instead of the newest one
  --help              prints this
END
}

fail() {
  echo "install: $*" >&2
  exit 1
}

fetch() {
  curl --proto '=https' --fail --silent --show-error --location --retry 2 --connect-timeout 20 "$@"
}

platform() {
  case "$(uname -s) $(uname -m)" in
    "Linux x86_64" | "Linux amd64") echo linux-x64 ;;
    "Linux aarch64" | "Linux arm64") echo linux-arm64 ;;
    Darwin*) echo macos ;;
    *) echo "$(uname -s)-$(uname -m)" ;;
  esac
}

# The packages from $libraries that aren't installed. Only Ubuntu and its relatives can tell.
missing_libraries() {
  command -v dpkg-query > /dev/null || return 0
  for library in $libraries; do
    [ "$(dpkg-query --show --showformat '${db:Status-Status}' "$library" 2> /dev/null)" = installed ] || printf ' %s' "$library"
  done
}

# Whether there's a graphics card that this user may not use.
locked_out() {
  for card in /dev/dri/renderD*; do
    [ -e "$card" ] || return 1
    if [ -r "$card" ] && [ -w "$card" ]; then return 1; fi
  done
}

# Whether a script in the folder $1 can start. It can't where "noexec" is set, which some systems do for /tmp.
can_run_in() {
  # If even writing fails, it's something else, and the next step says what.
  { printf '#!/bin/sh\n' > "$1/try" && chmod +x "$1/try"; } || return 0
  "$1/try" 2> /dev/null
}

# Everything is in functions, so that a download that's cut off does nothing.
main() {
  version=
  while [ $# -gt 0 ]; do
    case $1 in
      --version) [ $# -gt 1 ] && [ -n "$2" ] || fail "$1 needs a value"
        version=${2#v} && shift 2 ;;
      --version=?*) version=${1#*=} && version=${version#v} && shift ;;
      --help) usage && exit ;;
      *) usage >&2 && fail "there's no option $1" ;;
    esac
  done

  for needed in bash curl gzip sha256sum tar; do
    [ "$(uname -s)" = Linux ] || break
    command -v "$needed" > /dev/null || fail "this needs $needed, which isn't installed"
  done
  platform=$(platform)
  case " $platforms " in
    *" $platform "*) ;;
    *) fail "there's no $name to download for this system ($platform). $pages/build/ says how to build it" ;;
  esac
  grep -qw avx2 /proc/cpuinfo || fail "the download needs a processor with AVX2. $pages/build/ says how to build $name for this one"

  if [ -z "$version" ]; then
    # GitHub answers with the address of the newest release, which ends in its version.
    newest=$(fetch --head --output /dev/null --write-out '%{url_effective}' "$releases/latest") || fail "couldn't ask GitHub for the newest version"
    version=${newest##*/tag/v}
  fi
  case $version in
    *[!0-9A-Za-z.-]* | [!0-9]* | "") fail "\"$version\" isn't a version such as 0.2.1" ;;
  esac

  archive=$program-$version-$platform
  work=$(mktemp -d)
  trap 'rm -rf "$work"' EXIT
  trap 'exit 1' HUP INT TERM
  # Otherwise it would look as if the program itself doesn't work.
  can_run_in "$work" || fail "programs can't run in ${TMPDIR:-/tmp} on this system, so nothing was installed. Choose another folder for the download, such as your home folder:

  curl -fsSL $pages/install.sh | TMPDIR=\"\$HOME\" sh"
  fetch --output "$work/SHA256SUMS" "$releases/download/v$version/SHA256SUMS" || fail "couldn't get $name $version. All versions are at $releases"
  wanted=$(while read -r sum file; do [ "${file#\*}" != "$archive.tar.gz" ] || echo "$sum"; done < "$work/SHA256SUMS")
  [ -n "$wanted" ] || fail "$name $version has no program for $platform"
  fetch --output "$work/$archive.tar.gz" "$releases/download/v$version/$archive.tar.gz" || fail "couldn't get $archive.tar.gz"
  [ "$(sha256sum < "$work/$archive.tar.gz" | cut -d ' ' -f 1)" = "$wanted" ] || fail "the checksum of $archive.tar.gz is wrong, so nothing was installed"
  gzip -dc "$work/$archive.tar.gz" | tar -xf - -C "$work"

  missing=$(missing_libraries)
  # A library that's missing stops it here, before anything is installed.
  if ! said=$("$work/$archive/$program" --version 2>&1); then
    echo "$said" >&2
    [ -z "$missing" ] || fail "$name needs libraries that aren't installed. Run this, and then install $name again:

  sudo apt install$missing"
    fail "$name $version doesn't start on this system, so nothing was installed. It's for Ubuntu 24.04 or newer"
  fi
  # This is the script of that version. It knows where its files go.
  "$work/$archive/scripts/install.sh" "$work/$archive/$program" < /dev/null

  if [ -n "$missing" ]; then
    echo
    echo "$name needs these libraries too:"
    echo
    echo "  sudo apt install$missing"
  fi
  if locked_out; then
    echo
    echo "Your account may not use the graphics card yet. Run this, and then log out and in once:"
    echo
    echo "  sudo usermod -aG render $(id -un)"
  fi
}

main "$@"
