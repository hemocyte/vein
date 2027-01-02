---
title: Shortcuts
description: Every shortcut of Vein on Ubuntu and on a Mac, and how to choose your own.
---

| | Ubuntu | Mac | Name in the settings |
| --- | --- | --- | --- |
| New tab | Ctrl+Shift+T | Cmd+T | `new_tab` |
| Next tab | Ctrl+Tab | Ctrl+Tab | `next_tab` |
| Previous tab | Ctrl+Shift+Tab | Ctrl+Shift+Tab | `previous_tab` |
| Go to tab 1 to 9 | Alt+1 to Alt+9 | Cmd+1 to Cmd+9 | `go_to_tab` |
| Name the tab | Ctrl+Shift+R | Cmd+R | `name_tab` |
| Pin the tab, or take the pin out | Ctrl+Shift+P | Cmd+P | `pin_tab` |
| Show or hide the sidebar | Ctrl+Shift+S | Cmd+S | `sidebar` |
| Split to the right | Ctrl+Shift+D | Cmd+D | `split_beside` |
| Split below | Ctrl+Shift+E | Cmd+Shift+D | `split_below` |
| Go to the pane beside, above or below | Ctrl+Shift+arrow | Cmd+Option+arrow | `focus_left`, `focus_right`, `focus_up`, `focus_down` |
| Close the pane | Ctrl+Shift+W | Cmd+W | `close_pane` |
| Close the window | Ctrl+Shift+Q | Cmd+Q | `close_window` |
| Copy | Ctrl+Shift+C | Cmd+C | `copy` |
| Paste | Ctrl+Shift+V | Cmd+V | `paste` |
| Search | Ctrl+Shift+F | Cmd+F | `search` |
| Larger text | Ctrl+Plus | Cmd+Plus | `larger_text` |
| Smaller text | Ctrl+Minus | Cmd+Minus | `smaller_text` |
| The text size from the settings | Ctrl+0 | Cmd+0 | `usual_text` |

These always have the same keys:

| | Ubuntu | Mac |
| --- | --- | --- |
| Go to the previous or next prompt | Ctrl+Shift+Up, Ctrl+Shift+Down | Cmd+Up, Cmd+Down |
| Full screen | F11 | Cmd+Ctrl+F |
| [Open a link](links-and-pictures.md) | Ctrl+click | Cmd+click |

On a Mac, these also work in the command that you type, as in other programs:

| | Mac |
| --- | --- |
| Go to the start or end of the line | Cmd+Left, Cmd+Right |
| Go back or forward one word | Option+Left, Option+Right |
| Delete the word before the cursor | Option+Backspace |
| Delete the line | Cmd+Backspace |

Vein sends Ctrl+A, Ctrl+E, Alt+B, Alt+F, Alt+Backspace and Ctrl+U for them. On Ubuntu, those keys do the same in most shells. Bash keeps what is after the cursor when it deletes the line.

Shift+Option+Left and Shift+Option+Right also go by word. Up and Down with Option, or with Shift+Option, work as the arrow alone. So does every arrow with Shift, while no program runs. Programs that use the whole screen, such as Vim, get these as you press them.

Going to a prompt works when your shell marks its prompts and, on Ubuntu, when there is no pane that way.

A shortcut with nothing to do goes to the program. Examples are Alt+3 with two tabs, and Ctrl+Shift+Left in the leftmost pane.

## Choose your own

Put them under `[keys]` in the [settings file](settings.md):

```toml title="~/.config/vein/config.toml"
[keys]
new_tab = "ctrl+t"
go_to_tab = "ctrl"
pin_tab = ""
```

Your shortcut replaces the usual one, and `""` turns it off. What you leave out keeps its usual keys. `go_to_tab` takes only `ctrl`, `alt` or `cmd`, also together, because the key is the number of the tab.

A shortcut is one or more of `ctrl`, `shift`, `alt` or `option`, and `cmd` or `super`, and then the key. A key is a letter, a digit, a sign or one of these names:

- `tab`, `enter`, `space`, `backspace`, `insert`, `delete`
- `left`, `right`, `up`, `down`, `home`, `end`, `page_up`, `page_down`
- `plus`, `minus`
- `f1` to `f12`, without `f11`

Some rules:

- A shortcut needs Ctrl, Alt or Cmd, except with an F key or Insert.
- The old keys go to the program, except those of copy, paste and search, which then do nothing.
- When you give a shortcut the usual keys of another one, the other one stops working until it gets keys of its own.
- With `copy = "ctrl+c"`, the keys copy when text is selected, and otherwise stop the program as usual.
- On a Mac, Cmd+Q always closes the window.
