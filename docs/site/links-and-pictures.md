---
title: Links and pictures
description: Which links Vein opens and with what, and how programs can show pictures in it.
---

## Links

Ctrl+click opens a link, or Cmd+click on a Mac. A link gets an underline when the pointer is over it, and its address shows in the bottom left corner. Vein finds these, also when an address runs over several lines:

- web and file addresses
- links that a program marks itself
- places in a file, such as `src/main.rs:12:3`. The file opens, but not at that line.

In a program that uses the mouse, such as tmux or vim, open a link with Ctrl+Shift+click on Ubuntu. On a Mac, Cmd+click works there too.

### What opens it

On Ubuntu, Vein passes a link to `xdg-open`, or to `gio` when that is missing. On a Mac it's `open`. When a link can't be opened, a message at the bottom says why.

The text in a terminal can come from anyone, so a link never runs a program:

- On Ubuntu, the folder opens instead of a file that can run.
- On a Mac, a file only opens in the text editor or shows in the Finder.
- A file address of another computer doesn't open.

## Pictures

Programs can show pictures with the Kitty protocol or with Sixel. For example, this shows a photo in the terminal:

```sh
sudo apt install chafa
chafa photo.jpg
```

Moving pictures work with Kitty. iTerm2's own format doesn't work, so `imgcat` shows nothing.

A program has to send the picture itself, not the path of a file. Otherwise, text from another computer could find out which files you have.

Each pane keeps up to 256 MB of pictures, counted unpacked, and drops the oldest first. One pane can show at most 176 different pictures at once, and panes side by side share that number.
