# Vein

A small, fast terminal for Ubuntu and macOS, written in [Blood](https://blood-lang.org).

This is a prototype: one window with tabs in a sidebar, splits and a settings file. [docs/plan.md](docs/plan.md) has the decisions and the next steps.

Vein runs on Ubuntu 24.04 and 26.04, with an Intel or AMD processor. Build it on 26.04. The program from there runs on both, and nobody has tried to build it on 24.04.

## Build on Ubuntu

Needs Clang 19 or newer and a processor with AVX2, which most have since 2013. For an older one, put `BLOOD_CPU=generic` in front of `scripts/install.sh`.

```sh
sudo scripts/install-ubuntu.sh   # graphics driver, headers, libraries, and Alacritty and foot to compare with
scripts/install-toolchain.sh     # the right version of Blood, about 140 MB
scripts/install.sh               # builds Vein and puts it in the app menu, for you alone
```

The build takes about a minute. If you built Vein before 29 December 2026, run the first command once more, because it now installs the headers of Vulkan too.

Log out and in once after installing, so that you can use the graphics card. Then open Vein from the app menu, where a right click pins it to the dock, or type `vein`. If your shell doesn't find it, add `~/.local/bin` to your `PATH`. `vein -e htop` runs a command instead of your shell.

Run `scripts/install.sh` again to update. A window that is open keeps running the old version. `scripts/install.sh --remove` takes Vein away and leaves your settings and pinned tabs. Vein goes to `~/.local/bin/vein`.

`scripts/build.sh` only builds, into `build/vein`, which leaves the installed one alone. Both use the same settings and pinned tabs.

## Build on a Mac

Needs Apple Silicon, macOS 15 or newer and Xcode Command Line Tools 16.3 or newer. It builds and passes its unit tests on a Mac of GitHub, but nobody has opened its window on a Mac yet.

```sh
scripts/install-toolchain.sh   # the right version of Blood
scripts/build.sh               # puts the program at build/vein
```

## Shortcuts

These are the usual ones. You can [choose your own](#settings).

| | Ubuntu | Mac |
|---|---|---|
| New tab | Ctrl+Shift+T | Cmd+T |
| Split to the right | Ctrl+Shift+D | Cmd+D |
| Split below | Ctrl+Shift+E | Cmd+Shift+D |
| Close the pane | Ctrl+Shift+W | Cmd+W |
| Move to the pane beside, above or below | Ctrl+Shift+arrow | Cmd+Option+arrow |
| Next tab, previous tab | Ctrl+Tab, Ctrl+Shift+Tab | the same |
| Go to tab 1 to 9 | Alt+1 to Alt+9 | Cmd+1 to Cmd+9 |
| Show or hide the sidebar | Ctrl+Shift+S | Cmd+S |
| Pin the tab, or take the pin out | Ctrl+Shift+P | Cmd+P |
| Name the tab | Ctrl+Shift+R | Cmd+R |
| Close the window | Ctrl+Shift+Q | Cmd+Q |
| Copy, paste | Ctrl+Shift+C, Ctrl+Shift+V | Cmd+C, Cmd+V |
| Search | Ctrl+Shift+F | Cmd+F |
| Larger or smaller text | Ctrl and + or - | Cmd and + or - |
| The text size from the settings | Ctrl+0 | Cmd+0 |
| Go to the previous or next prompt | Ctrl+Shift+Up, Ctrl+Shift+Down | Cmd+Up, Cmd+Down |
| Full screen | F11 | Cmd+Ctrl+F |
| Open a link | Ctrl+click | Cmd+click |

Going to a prompt works when your shell marks its prompts and, on Ubuntu, when there is no pane that way.

Closing a pane, a tab or the window with a program still running asks first, with a line at the bottom. Close it again within five seconds to end the program. An idle shell closes at once, and so does one with jobs in the background. A pane opened with `-e` closes without a question.

The shell then hears that its terminal is gone, as in other terminals, so it saves its history, and what you started with `nohup` goes on, like any program that ignores this signal. Vein ends a shell that is still there after two seconds.

The search looks through everything the pane has kept, and starts at the newest match. Enter goes to an older one, Shift+Enter to a newer one, and Escape ends the search.

A new text size counts for every tab until Vein closes. For good, set `font_size` in the settings.

A dead key types its own sign when the next key can't be combined with it. So on a Danish keyboard `~` and then `/` gives `~/`, without the space bar.

Programs can copy text too, such as vim and tmux over ssh, but only in the pane you are using. A message tells you when one does.

A click focuses a pane, and dragging the gap between two panes resizes them. New tabs and splits start in the folder of the pane you were in.

A shortcut with nothing to do goes to the program: Alt+3 with two tabs, or Ctrl+Shift+Left in the leftmost pane.

## Sidebar and pinned tabs

The sidebar lists the tabs, each with its name, folder and Git branch. The name is the title that the shell or program sets, so it can change, until you give the tab a name of your own. A dot marks a tab that printed something while you were in another one. Click a row to go to that tab, the pin to pin it, and the cross that shows under the pointer to close it. Drag a row to move the tab. Pinned tabs stay above the others. Drag the ground between the sidebar and the panes to make the sidebar wider or narrower. With the sidebar hidden, nothing on the screen shows the other tabs, but the shortcuts still work.

To name a tab, click its row twice or press the shortcut, type, and press Enter. A click elsewhere keeps the name too, and Escape drops it. An empty name brings the title back. The window gets the name as well. The name of a tab without a pin goes with the tab.

A pinned tab is still there the next time you open Vein, with its name, its splits and the folder of every pane. It is grey until you go to it with a click or with Alt+1 to Alt+9, and only then do its shells start. Ctrl+Tab leaves grey tabs out. What was running or printed before is not saved. When a folder is not there, such as one on a drive, the shell starts in your home folder, and Vein remembers the old folder until you go to another one. Vein itself opens with a new tab below the pinned ones.

`exit` in the last shell of a pinned tab leaves it in the list, grey. The close shortcut and the cross remove it for good, and so does taking the pin out of a grey one.

The pinned tabs and the width of the sidebar are in `~/.local/state/vein/tabs.json`, or under `$XDG_STATE_HOME` when that is set. All windows share them, but a window shows the pins of another one only after it is opened again.

## The window

The panes lie as panels on a darker ground, or on a lighter one when the background is black. With more than one pane, the one that you type in has an edge in the colour of the cursor.

GNOME draws no title bar for Vein. There, and on other desktops without one, the sidebar has buttons at the top to close, hide and enlarge the window. They are dots until the pointer is over them. Drag the ground above the panes or the empty part of the sidebar to move the window, and its edges and corners to resize it. At the top only the outermost 3 points resize. Without the sidebar there are no buttons, but the ground still works.

## Links

A link gets an underline when the pointer is over it, and its address shows in the bottom left corner. Vein finds web addresses, file addresses, links that a program marks itself, and places in a file such as `src/main.rs:12:3`. An address may run over several lines.

In a program that uses the mouse, such as tmux or vim, open a link with Ctrl+Shift+click on Ubuntu. On a Mac Cmd+click works there too.

Vein passes a link to `xdg-open`, or `gio` when that is missing, and to `open` on a Mac. A link never runs a program: on Ubuntu a file that can run opens its folder instead, and on a Mac files only open in the text editor or show in the Finder. A place in a file opens the file, but not at that line. When a link can't be opened, a message at the bottom says why for five seconds.

## Pictures

Programs can show pictures with the Kitty protocol or with Sixel, for example `chafa photo.jpg`. Moving pictures work with Kitty. A program has to send the picture itself, not the path of a file, because otherwise text from another computer could find out which files you have. iTerm2's own format does not work, so `imgcat` shows nothing.

Each pane keeps up to 256 MB of pictures, counted unpacked, and drops the oldest first. One pane can show at most 176 different pictures at once, and panes side by side share that number.

## The line at the bottom of a pane

It shows the engine of the project you are in, with its version, and the Git branch. Vein knows Blood, Bun, Go, Node and Rust, each in its own colour. It looks for `package.blood`, `workspace.blood`, `Cargo.toml`, `go.mod`, `bun.lock`, `bun.lockb`, `bunfig.toml` or `package.json`, from the pane's folder up to the top of the repository. Your home folder itself doesn't count. While a program such as `npm` or `cargo` runs, the line shows its engine instead.

The version is the one that a new pane in that folder would get. Vein asks your shell for it in the background, so it follows tools such as fnm, nvm and rustup. After `fnm use` in a pane, the line keeps the old version, and shows none while Node runs there. Vein never starts the running program itself to ask. It asks again after ten minutes. When a file such as `rust-toolchain.toml` names a path instead of a version, Vein doesn't ask, because that would start a program of the project's choice.

`info_bar = false` turns the line off. A low pane doesn't have it.

## Settings

Vein reads `~/.config/vein/config.toml`, on a Mac too, or `$XDG_CONFIG_HOME/vein/config.toml` when that is set. The file is optional and Vein never writes to it. [docs/config.toml](docs/config.toml) lists every setting with its default.

```toml
font = "JetBrains Mono"
font_size = 14
theme = "nord"

[keys]
new_tab = "ctrl+t"
pin_tab = ""

[colors]
background = "#1e1e2e"
```

A shortcut under `[keys]` replaces the usual one, and `""` turns it off. The old keys then go to the program, except those of copy, paste and search, which do nothing. When you give a shortcut the usual keys of another one, the other one stops working until it gets keys of its own. A shortcut needs Ctrl, Alt or Cmd, except for the F keys and Insert. F11 can't be used, and on a Mac Cmd+Q always closes the window. With `copy = "ctrl+c"` the key copies when text is selected, and otherwise stops the program as usual.

Without a `font`, Vein takes the monospaced font of the system. When that one has no bold, it takes the first of these that is installed with regular, bold, italic and bold italic: DejaVu Sans Mono, Ubuntu Sans Mono, Ubuntu Mono, JetBrains Mono, Liberation Mono or FreeMono. A font without a bold or italic of its own shows normal letters instead.

Emoji are in colour with Ubuntu's `fonts-noto-color-emoji`. Other signs that your font lacks come from whichever installed font has them. A sign that none has shows as a box.

There are twelve themes: `moss`, which is the default, `dark`, `light`, `catppuccin-latte`, `catppuccin-mocha`, `dracula`, `gruvbox-dark`, `gruvbox-light`, `nord`, `solarized-dark`, `solarized-light` and `tokyo-night`. Colors under `[colors]` replace single colors of the theme.

Signs such as `->` and `!=` join into one when the font has ligatures, as Fira Code, JetBrains Mono and Cascadia Code do. Ubuntu has them as `fonts-firacode`, `fonts-jetbrains-mono` and `fonts-cascadia-code`. There is no setting to turn ligatures off. Pick a font without them instead, such as JetBrains Mono NL or Cascadia Mono.

A saved change shows within about a second. The font and its size, the theme and single colors, the shortcuts, `info_bar`, `cursor_blink`, `copy_on_select` and `option_as_alt` change in every open pane. `shell` and `scrollback` count for new tabs and splits, `columns` and `rows` for new windows.

When something in the file is wrong, a bar at the bottom of the window says what, and Vein keeps the settings it had. At start it uses the settings that are fine.

## Work on it

`scripts/check.py` builds Vein and runs every test, and skips what your computer can't do. `scripts/check.py --quick` leaves out most window tests. GitHub runs that one for pull requests and for `main`, without a graphics card, and on a Mac only for `main` or by hand, because minutes on a Mac cost ten times as much.

`scripts/bench-check.py` measures Vein and compares it with `bench/baseline.json`, or with another Vein that you name with `--vs`.

`scripts/bench.sh` compares Vein with Alacritty and foot in a display without a screen:

```sh
scripts/bench.sh start 8       # start time and memory
scripts/bench.sh latency 1     # from a key press to the changed picture
scripts/bench.sh speed 3       # how fast it reads text
VEIN_SIZE=800x600 scripts/bench.sh latency 1
```

Run `scripts/setup.sh` once first. It unpacks sway and a few tools in `~/.cache/vein-tools` without installing them. The benchmark only works on Linux, so there is nothing to measure the Mac with yet. `VEIN_TRACE=1` makes Vein print when its window, fonts and first frame were ready.

`tests/window/tabs.sh` presses the shortcuts and uses the mouse in the same kind of display, and checks what each step did. `closing.sh` next to it checks what closes the window, `ending.sh` how shells end with their panes, `sidebar.sh` pins tabs and starts Vein again, `names.sh` names tabs, and `config.sh` edits the settings file while Vein runs. `themes.sh` reads colours off the screen, `links.sh` clicks on links with a fake opener, `images.sh` shows pictures, `ligatures.sh` compares a font with its twin without ligatures, `fonts.sh` looks at bold and italic in several fonts, `emoji.sh` reads the colours of emoji off the screen, `signs.sh` looks for signs that the font lacks, `keyboard.sh` types on a Danish keyboard, `keys.sh` presses shortcuts from the settings, `info.sh` looks at the line at the bottom of a pane and at the sidebar while it moves, `search.sh` searches, `packing.sh` looks at the memory of long histories, `redraws.sh` counts the frames of programs that redraw a lot and how often one that prints word by word wakes Vein, `clipboard.sh` copies from programs in all kinds of panes, `dragging.sh` drags tabs and the edge of the sidebar, `install.sh` installs Vein in an empty home folder and starts it from there, `changed.sh` looks for old pixels that stay on the screen, also against a Vein that draws every frame whole (`VEIN_DRAW_ALL=1`), `start.sh` checks which graphics drivers get loaded, and `buttons.sh` presses the window buttons and drags the edges. With `VEIN_OWN_BUTTONS=1`, `sidebar.sh`, `dragging.sh`, `names.sh`, `info.sh` and `changed.sh` test the sidebar with the window buttons. They need `scripts/setup.sh` once and `jq`, and `gnome.py` needs `python3-gi`. Each takes about a minute or less, with empty settings instead of yours, unless `VEIN_CONFIG_HOME` names a folder:

```sh
scripts/test-window.sh                 # all of them, four at a time
scripts/test-window.sh tabs sidebar    # some of them
```

`VEIN_SOFTWARE=1` lets the processor draw instead of the graphics card, and `start.sh` is skipped then. `scripts/test-window.sh --vein path/to/vein tabs` tests another Vein. To give `changed.sh` a seed, start it by itself:

```sh
scripts/lib/build-driver.sh
VEIN_SIZE=900x600 scripts/compositor.sh tests/window/changed.sh build/vein 7
```

`gnome.py` moves, resizes and enlarges Vein in GNOME's own window manager. `scripts/setup.sh --gnome` unpacks that in `~/.cache/vein-tools` without installing it:

```sh
scripts/setup.sh --gnome
scripts/mutter.sh tests/window/gnome.py
```
