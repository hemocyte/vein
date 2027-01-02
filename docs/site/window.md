---
title: Panes and the window
description: How to split a tab, close a program, search, copy, and move or resize the window.
---

## Panes

Ctrl+Shift+D splits a pane to the right, and Ctrl+Shift+E below. On a Mac that's Cmd+D and Cmd+Shift+D. A split starts in the folder of the pane you were in.

A click focuses a pane, and so do the [shortcuts](shortcuts.md) with the arrows. With more than one pane, the one you type in has an edge in the color of the cursor. Drag the gap between two panes to resize them.

On a Mac, the folder of the pane you type in is at the top of the window, next to the window buttons.

## Closing

If a program still runs in the pane, tab or window that you close, Vein asks first, with a line at the bottom. Close it again within five seconds to end the program. An idle shell closes at once, and so does one with jobs in the background. A pane opened with `vein -e` closes without a question, unless its command has started another program in front, as a shell does.

The shell then hears that its terminal is gone, as in other terminals. So it saves its history, and what you started with `nohup` goes on. Vein ends a shell that is still there after two seconds.

## Search

Ctrl+Shift+F, or Cmd+F on a Mac, searches through everything the pane has kept. It starts at the newest match.

| Key | What it does |
| --- | --- |
| Enter | Goes to an older match |
| Shift+Enter | Goes to a newer match |
| Escape | Ends the search |

A pane keeps 10,000 lines above the screen. The setting [`scrollback`](settings.md) changes that.

## Copying

Select text with the mouse, and press Ctrl+Shift+C, or Cmd+C on a Mac. With `copy_on_select = true` in the [settings](settings.md), selecting it is enough.

Programs can copy text too, such as vim and tmux over SSH, but only in the pane you are using. A message tells you when one does.

## Text size

Ctrl or Cmd with Plus and Minus changes the text size in every tab, until you close Vein. To keep it, set `font_size` in the [settings](settings.md).

## Dead keys

A dead key types its own sign when the next key can't be combined with it. On a Danish keyboard, `~` and then `/` gives `~/`, without the space bar.

## Moving and resizing the window

GNOME draws no title bar for Vein. There, and on other desktops without one, the sidebar has buttons at the top to close, hide and enlarge the window. They are dots until the pointer is over them.

- To move the window, drag the space above the panes or the empty part of the sidebar.
- To resize it, drag its edges and corners. At the top, only the outermost 3 points resize.

There are no buttons while the [sidebar](tabs.md) is hidden, but you can still move and resize the window. Ctrl+Shift+S shows it again.
