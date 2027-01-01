---
title: Build it yourself
description: How to build Vein on Ubuntu or on a Mac.
---

Both ways start in a clone of the repository:

```sh
git clone https://github.com/hemocyte/vein.git
cd vein
```

Vein needs one exact version of Blood, which `scripts/install-toolchain.sh` gets. It only goes to `~/.cache/vein-tools`, so it doesn't touch a Blood that you have.

## On Ubuntu

Build it on 26.04. The program from there also runs on 24.04, and nobody has tried to build it on 24.04. It takes Clang 19 or newer, which the first command installs.

```sh
sudo apt install clang
sudo scripts/install-ubuntu.sh   # graphics driver, headers, libraries, and Alacritty and foot to compare with
scripts/install-toolchain.sh     # Blood, about 140 MB
scripts/install.sh               # builds Vein and puts it in the app menu, for you alone
```

The build takes about a minute. Log out and in once after it, so that you can use the graphics card.

To update, pull the changes, and run the last two commands again.

For a processor without AVX2, put `BLOOD_CPU=generic` in front of `scripts/install.sh`.

## On a Mac

> [!WARNING]
> Vein builds and passes its unit tests on a Mac of GitHub, but nobody has opened its window on a Mac yet. If you do, please [tell how it went](https://github.com/hemocyte/vein/issues).

It takes Apple silicon, macOS 15 or newer, and version 16.3 or newer of the Xcode Command Line Tools.

```sh
scripts/install-toolchain.sh
scripts/build
```

The program is then at `build/vein`. There's no app for it yet.

## Without installing it

`scripts/build` only builds, also on Ubuntu, and leaves an installed Vein alone. Both use the same settings and pinned tabs.

[CONTRIBUTING.md](https://github.com/hemocyte/vein/blob/main/CONTRIBUTING.md) explains how to test a change.
