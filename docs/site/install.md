---
title: Install
description: How to install Vein on Ubuntu, update it, check where it was built, and remove it.
---

```sh
curl -fsSL https://hemocyte.github.io/vein/install.sh | sh
```

This downloads the newest version, compares its SHA-256, and installs it in `~/.local`, for you alone. It never uses `sudo`. If a library is missing, or your account may not use the graphics card, it prints the command that changes that.

Then open Vein from the app menu, where a right click pins it to the dock, or type `vein`. If your shell doesn't find it, log out and in once, or add `~/.local/bin` to your `PATH`.

The download is for Ubuntu 24.04 and 26.04, with an Intel or AMD processor that has AVX2. Most have it since 2013. For another processor or a Mac, [build it yourself](build.md).

## Another version

The [script](https://hemocyte.github.io/vein/install.sh) installs an older version with `--version`, which goes after `sh -s --`:

```sh
curl -fsSL https://hemocyte.github.io/vein/install.sh | sh -s -- --version 0.2.1
```

## What it needs

A desktop has most of these libraries and fonts already. This installs all of them:

```sh
sudo apt install mesa-vulkan-drivers libvulkan1 libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 \
  libharfbuzz0b libfontconfig1 libfreetype6 fonts-dejavu-core fonts-dejavu-mono fonts-noto-color-emoji
```

This lets your account use the graphics card without root, after you log out and in once:

```sh
sudo usermod -aG render "$USER"
```

## Update it

```sh
vein update
```

This gets the newest version, compares its SHA-256, and installs it over the old one. A window that is open keeps running the old version, and the next one you open is the new one. It only updates a Vein in `~/.local/bin`, which is where the script above puts it. The [changelog](https://github.com/hemocyte/vein/blob/main/CHANGELOG.md) says what's new.

`vein update --check` only says whether there's a newer version. Its exit status is 0 if you have the newest one, 1 if there's a newer one, and 2 if it couldn't find out. `vein update` ends with 0, or with 2 if it didn't work.

Vein 0.2.1 and older don't have this command, so run the script above again for those. On a Mac, [build it again](build.md).

## Check where it was built

A workflow of the repository builds each released program, and signs a statement about that. The [GitHub CLI](https://cli.github.com) can check it for a download. The last command compares the program in the download with the one that you installed:

```sh
version=0.3.1
name=vein-$version-linux-x64
gh release download "v$version" --repo hemocyte/vein --pattern "$name.tar.gz"
gh attestation verify "$name.tar.gz" --repo hemocyte/vein
tar -xzOf "$name.tar.gz" "$name/vein" | cmp - ~/.local/bin/vein
```

## Remove it

```sh
rm ~/.local/bin/vein ~/.local/share/applications/vein.desktop ~/.local/share/icons/hicolor/scalable/apps/vein.svg
```

These are the program, its entry in the app menu and its icon. Your settings in `~/.config/vein` and your pinned tabs in `~/.local/state/vein` stay, so remove those folders too if you don't want them.

## Build it yourself

Building Vein takes about a minute. [Build it yourself](build.md) has the commands for Ubuntu and for a Mac.

## Command line

| Command | What it does |
| --- | --- |
| `vein` | Opens a window |
| `vein -e htop` | Runs a command instead of your shell. Everything after `-e` belongs to the command |
| `vein update` | Gets the [newest version](#update-it) |
| `vein update --check` | Only says whether there's a newer version |
| `vein --version` | Prints the version |
| `vein --help` | Prints the options |

## Where the files are

| File | What it is |
| --- | --- |
| `~/.local/bin/vein` | The program |
| `~/.local/share/applications/vein.desktop` | The entry in the app menu |
| `~/.local/share/icons/hicolor/scalable/apps/vein.svg` | The icon |
| `~/.config/vein/config.toml` | [Your settings](settings.md), when you make that file |
| `~/.local/state/vein/tabs.json` | Your [pinned tabs](tabs.md), the width of the sidebar and whether it is hidden |

`XDG_DATA_HOME`, `XDG_CONFIG_HOME` and `XDG_STATE_HOME` count for the last four when they are set.
