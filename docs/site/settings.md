---
title: Settings
description: Where the settings file of Vein is, every setting with its default, and when a change counts.
---

Vein reads `~/.config/vein/config.toml`, on a Mac too, or `$XDG_CONFIG_HOME/vein/config.toml` when that is set. The file is optional, and Vein never writes to it.

```toml title="~/.config/vein/config.toml"
font = "JetBrains Mono"
font_size = 14
theme = "nord"

[keys]
new_tab = "ctrl+t"

[colors]
background = "#1e1e2e"
```

[docs/config.toml](https://github.com/hemocyte/vein/blob/main/docs/config.toml) in the repository has every setting, to copy from.

## Every setting

| Setting | Default | What it is |
| --- | --- | --- |
| `font` | `""` | A [font](fonts.md). `""` is the monospaced font of the system |
| `font_size` | `13` | In points, from 6 to 72 |
| `theme` | `"moss"` | One of the [themes](themes.md) |
| `shell` | `""` | The full path of the program in new tabs and splits. `""` is the program in `$SHELL`, which is usually the shell of your user account. If that program can't start, Vein opens `/bin/sh` and says so |
| `columns` | `100` | The width of a new window in characters, from 20 to 500 |
| `rows` | `30` | The height of a new window in lines, from 5 to 200 |
| `scrollback` | `10000` | The lines to keep above the screen, from 0 to 1000000 |
| `info_bar` | `true` | The [line at the bottom](info-bar.md) of a pane |
| `cursor_blink` | `true` | Whether the cursor blinks |
| `copy_on_select` | `false` | Copy text as soon as you select it |
| `option_as_alt` | `false` | Use Option as Alt, on a Mac only. The characters that you type with Option stop working then |

Two tables come after them, because in TOML everything below a table's name belongs to the table:

- `[keys]` has [your own shortcuts](shortcuts.md#choose-your-own).
- `[colors]` has [your own colors](themes.md#your-own-colors).

On a Mac, zsh, bash and fish start as login shells, so they read files such as `~/.zprofile`.

## When a change counts

Vein notices a saved change within about a second.

- `shell` and `scrollback` count for new tabs and splits.
- `columns` and `rows` count for new windows.
- Everything else changes in every open pane.

## Mistakes in the file

When something in the file is wrong, a bar at the bottom of the window says what, and Vein keeps the settings it had. When Vein starts with such a file, it uses the settings that are fine. If the mistake is one of TOML itself, such as a missing quote, it can read none of them and uses the defaults.
