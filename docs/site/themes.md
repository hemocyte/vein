---
title: Themes
description: The twelve themes of Vein, and how to change single colors.
---

Set a theme in the [settings file](settings.md). An open window changes about a second after you save it.

```toml title="~/.config/vein/config.toml"
theme = "tokyo-night"
```

Vein doesn't follow the dark mode of the system.

## The twelve themes

| | |
| --- | --- |
| ![The theme moss](pictures/theme-moss.png) | ![The theme dark](pictures/theme-dark.png) |
| `moss`, the default | `dark` |
| ![The theme light](pictures/theme-light.png) | ![The theme catppuccin-latte](pictures/theme-catppuccin-latte.png) |
| `light` | `catppuccin-latte` |
| ![The theme catppuccin-mocha](pictures/theme-catppuccin-mocha.png) | ![The theme dracula](pictures/theme-dracula.png) |
| `catppuccin-mocha` | `dracula` |
| ![The theme gruvbox-dark](pictures/theme-gruvbox-dark.png) | ![The theme gruvbox-light](pictures/theme-gruvbox-light.png) |
| `gruvbox-dark` | `gruvbox-light` |
| ![The theme nord](pictures/theme-nord.png) | ![The theme solarized-dark](pictures/theme-solarized-dark.png) |
| `nord` | `solarized-dark` |
| ![The theme solarized-light](pictures/theme-solarized-light.png) | ![The theme tokyo-night](pictures/theme-tokyo-night.png) |
| `solarized-light` | `tokyo-night` |

## Your own colors

Colors under `[colors]` replace single colors of the theme:

```toml title="~/.config/vein/config.toml"
theme = "nord"

[colors]
background = "#1e1e2e"
bright_blue = "#74c7ec"
```

A color is `#` and six digits, such as `#1e1e2e`. These are the names:

| Name | What it colors |
| --- | --- |
| `background`, `foreground` | The panes and the text |
| `cursor`, `cursor_text` | The cursor, and the letter in it |
| `selection` | The background of selected text |
| `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white` | The colors that programs use |
| `bright_black` to `bright_white` | The brighter ones of the same eight |

The sidebar and the info bar get their colors from the background, the text and the cursor. They always keep enough contrast.
