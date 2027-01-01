---
title: Fonts
description: Which font Vein uses, and what to install for bold text, ligatures, emoji and other signs.
---

Set a font in the [settings file](settings.md):

```toml title="~/.config/vein/config.toml"
font = "JetBrains Mono"
font_size = 14
```

`fc-list :mono family` lists the monospaced fonts that you have on Ubuntu.

When that font isn't installed or isn't monospaced, a bar at the bottom of the window says so, and Vein keeps the font it had.

Without a `font`, Vein takes the monospaced font of the system. When that one has no bold, it takes the first of these that is installed with regular, bold, italic and bold italic: DejaVu Sans Mono, Ubuntu Sans Mono, Ubuntu Mono, JetBrains Mono, Liberation Mono, FreeMono.

When a font has no bold or italic of its own, Vein shows normal letters instead.

## Ligatures

Signs such as `->` and `!=` join into one when the font has ligatures. These fonts of Ubuntu do:

| Font | Package | The same without ligatures |
| --- | --- | --- |
| JetBrains Mono | `fonts-jetbrains-mono` | JetBrains Mono NL |
| Cascadia Code | `fonts-cascadia-code` | Cascadia Mono |
| Fira Code | `fonts-firacode` | |

There's no setting to turn ligatures off, so pick a font without them instead.

## Emoji and other signs

Emoji are in color with Ubuntu's `fonts-noto-color-emoji`. Other signs that your font lacks come from whichever installed font has them, except variable fonts, which have all their weights in one file, and bitmap fonts. A sign that none has shows as a box.
