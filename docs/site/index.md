---
title: Vein
description: A small, fast terminal for Ubuntu and macOS, with tabs in a sidebar, splits and one settings file.
---

Vein is a terminal written in [Blood](https://blood-lang.org). It answers a key press in about [3.5 milliseconds](speed.md), opens in 21 milliseconds, and keeps your tabs in a sidebar.

![A window of Vein. The sidebar has four tabs, and two of them are pinned. Three panes show a Git diff, the result of some tests and a Git log.](pictures/window.png)

[Install it](install.md), and then look at the [shortcuts](shortcuts.md).

> [!NOTE]
> Vein is a prototype. It runs on Ubuntu 24.04 and 26.04. It also runs on a Mac with Apple silicon when you [build it yourself](build.md), but only one person has tried that, and not for long.

## What it has

- [Tabs in a sidebar](tabs.md), each with its folder and Git branch. A pinned tab comes back with its splits and folders when you open Vein again.
- [Splits](window.md), and a search through everything a pane has kept.
- [Links and pictures](links-and-pictures.md), with the Kitty protocol and Sixel.
- [A line below each pane](info-bar.md) with the engine of the project, its version and the Git branch.
- [One settings file](settings.md), whose changes show within about a second, and [twelve themes](themes.md).

It won't get AI, accounts, telemetry, plugins, a settings window or an SSH client. A feature that measurably slows down typing or the start is fixed or dropped.

## About the project

Please [report problems](https://github.com/hemocyte/vein/issues), also when a program, a font or your desktop looks wrong in Vein. The [changelog](https://github.com/hemocyte/vein/blob/main/CHANGELOG.md) has what's new in each version, and [decisions.md](https://github.com/hemocyte/vein/blob/main/docs/decisions.md) the reasons behind what Vein does.

Vein is under the [MIT license](https://github.com/hemocyte/vein/blob/main/LICENSE).
