---
title: Tabs and the sidebar
description: How to name, move, pin and reopen tabs in Vein, and what a pinned tab brings back.
---

The sidebar lists the tabs, each with its name, folder and Git branch. A dot marks a tab that printed something while you were in another one.

![The sidebar with four tabs. The first two are pinned and stay above the others, and the last one has a dot.](pictures/sidebar.png)

- Click a row to go to that tab.
- Click the pin to [pin the tab](#pinned-tabs), and the cross that shows under the pointer to close it.
- Drag a row to move the tab. Pinned tabs stay above the others.
- Drag the space between the sidebar and the panes to make the sidebar wider or narrower.

Ctrl+Shift+S shows and hides the sidebar, or Cmd+S on a Mac. When you open Vein again, the sidebar is as you left it. Nothing on the screen shows the other tabs while it is hidden, but the [shortcuts](shortcuts.md) still work.

A new tab starts in the folder of the pane you were in, or in your home folder if a shell can't start there.

## Names

The name of a tab is the title that the shell or program sets, so it can change, until you give the tab a name of your own. The window gets the same name.

To name a tab, click its row twice or press Ctrl+Shift+R, or Cmd+R on a Mac. Type the name and press Enter. A click elsewhere keeps the name too, and Escape drops it. An empty name brings the title back.

The name of a tab without a pin goes with the tab.

## Closed tabs

Ctrl+Shift+T, or Cmd+Shift+T on a Mac, reopens the tab that you closed last. It comes back in its old place, with its name, its splits and the folder of every pane. Press it again for the tab before that one.

The shells start again, so what was running or printed in the tab is gone. A folder that no longer exists becomes your home folder.

It doesn't matter how the tab was closed, and a pinned tab comes back pinned. Vein remembers the last ten tabs until you close the window. A single pane of a split doesn't come back.

## Pinned tabs

A pinned tab is still there the next time you open Vein, with its name, its splits and the folder of every pane. It's gray until you go to it with a click or with Alt+1 to Alt+9, and only then do its shells start. Ctrl+Tab leaves gray tabs out. Vein itself opens with a new tab below the pinned ones.

Vein doesn't save what was running or printed in the tab.

When a folder isn't there, such as one on a drive, the shell starts in your home folder. Vein remembers the old folder until you go to another one.

`exit` in the last shell of a pinned tab leaves the tab in the list, gray. These close it:

- the shortcut that closes a pane, in the last one
- the cross in its row
- taking the pin out of a gray tab

Until you close the window, you can [reopen it](#closed-tabs).

## Several windows

The pinned tabs, the width of the sidebar and whether it is hidden are in `~/.local/state/vein/tabs.json`, or under `$XDG_STATE_HOME` when that is set. All windows share them, but a window shows the pins of another one only after you open it again.
