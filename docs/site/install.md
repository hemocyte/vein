---
title: Install
description: How to download Vein for Ubuntu, check the download, update it and remove it.
---

The download is for Ubuntu 24.04 and 26.04, with an Intel or AMD processor that has AVX2. Most have it since 2013. For another processor or a Mac, [build it yourself](build.md).

## Download it

These commands download Vein and compare its SHA-256:

```sh
version=0.2.0
curl -fLO "https://github.com/hemocyte/vein/releases/download/v$version/vein-$version-linux-x64.tar.gz"
curl -fLO "https://github.com/hemocyte/vein/releases/download/v$version/SHA256SUMS"
sha256sum --check SHA256SUMS
```

## Check where it was built

A workflow of the repository builds each released program, and signs a statement about that. The [GitHub CLI](https://cli.github.com) can check it:

```sh
gh attestation verify "vein-$version-linux-x64.tar.gz" --repo hemocyte/vein
```

## Install it

Install the libraries and fonts that Vein needs. A desktop has most of them already.

```sh
sudo apt install mesa-vulkan-drivers libvulkan1 libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 \
  libharfbuzz0b libfontconfig1 libfreetype6 fonts-dejavu-core fonts-dejavu-mono fonts-noto-color-emoji
```

Let your account use the graphics card without root:

```sh
sudo usermod -aG render "$USER"
```

Then install Vein, for you alone:

```sh
tar -xzf "vein-$version-linux-x64.tar.gz"
cd "vein-$version-linux-x64"
scripts/install.sh vein
```

Log out and in once. Then open Vein from the app menu, where a right click pins it to the dock, or type `vein`. If your shell doesn't find it, add `~/.local/bin` to your `PATH`.

## Update it

Download the new version with the commands above, and run its `scripts/install.sh vein`. A window that is open keeps running the old version. The [changelog](https://github.com/hemocyte/vein/blob/main/CHANGELOG.md) says what's new.

## Remove it

Run this in the folder of a download, of any version:

```sh
scripts/install.sh --remove
```

It removes the program, its icon and its entry in the app menu. Your settings in `~/.config/vein` and your pinned tabs in `~/.local/state/vein` stay, so remove those folders too if you don't want them.

## Build it yourself

Building Vein takes about a minute. [Build it yourself](build.md) has the commands for Ubuntu and for a Mac.

## Command line

| Command | What it does |
| --- | --- |
| `vein` | Opens a window |
| `vein -e htop` | Runs a command instead of your shell. Everything after `-e` belongs to the command |
| `vein --version` | Prints the version |
| `vein --help` | Prints the options |

## Where the files are

| File | What it is |
| --- | --- |
| `~/.local/bin/vein` | The program |
| `~/.local/share/applications/vein.desktop` | The entry in the app menu |
| `~/.local/share/icons/hicolor/scalable/apps/vein.svg` | The icon |
| `~/.config/vein/config.toml` | [Your settings](settings.md), when you make that file |
| `~/.local/state/vein/tabs.json` | Your [pinned tabs](tabs.md) and the width of the sidebar |

`XDG_DATA_HOME`, `XDG_CONFIG_HOME` and `XDG_STATE_HOME` count for the last four when they are set.
