# Vein

A small, fast terminal for Ubuntu and macOS, written in [Blood](https://blood-lang.org).

This is a prototype: one window with tabs, splits and a settings file. [docs/plan.md](docs/plan.md) has the decisions and the next steps.

## Build on Ubuntu

Needs Blood, Clang 19 or newer, and Rust from [rustup.rs](https://rustup.rs).

```sh
sudo tools/install-ubuntu.sh   # graphics driver, libraries, and Alacritty and foot to compare with
tools/build.sh
build/vein
```

The first build takes about two minutes, because it also makes Vein's own version of the graphics library wgpu-native. That becomes part of `build/vein`, so there is nothing else to install.

Log out and in once after installing, so that you can use the graphics card. `build/vein -e htop` runs a command instead of your shell.

## Build on a Mac

Needs Apple Silicon, macOS 15 or newer and Xcode Command Line Tools 16.3 or newer. Nobody has tried it yet.

```sh
blood build --release vein.main -o build/vein
```

## Shortcuts

| | Ubuntu | Mac |
|---|---|---|
| New tab | Ctrl+Shift+T | Cmd+T |
| Split to the right | Ctrl+Shift+D | Cmd+D |
| Split below | Ctrl+Shift+E | Cmd+Shift+D |
| Close the pane | Ctrl+Shift+W | Cmd+W |
| Move to the pane beside, above or below | Ctrl+Shift+arrow | Cmd+Option+arrow |
| Next tab, previous tab | Ctrl+Tab, Ctrl+Shift+Tab | the same |
| Go to tab 1 to 9 | Alt+1 to Alt+9 | Cmd+1 to Cmd+9 |
| Close the window | Ctrl+Shift+Q | Cmd+Q |
| Open a link | Ctrl+click | Cmd+click |

Closing a pane or the window ends its programs without asking. A click focuses a pane or a tab, and dragging the line between two panes resizes them. New tabs and splits start in the folder of the pane you were in. The tab bar shows from the second tab on.

A shortcut with nothing to do goes to the program: Alt+3 with two tabs, or Ctrl+Shift+Left in the leftmost pane.

## Links

A link gets an underline when the pointer is over it, and its address shows in the bottom left corner. Vein finds web addresses, file addresses, links that a program marks itself, and places in a file such as `src/main.rs:12:3`. An address may run over several lines.

In a program that uses the mouse, such as tmux or vim, open a link with Ctrl+Shift+click on Ubuntu. On a Mac Cmd+click works there too.

Vein passes a link to `xdg-open`, or `gio` when that is missing, and to `open` on a Mac. A link never runs a program: on Ubuntu a file that can run opens its folder instead, and on a Mac files only open in the text editor or show in the Finder. A place in a file opens the file, but not at that line. When a link can't be opened, a message at the bottom says why for five seconds.

## Pictures

Programs can show pictures with the Kitty protocol or with Sixel, for example `chafa photo.jpg`. Moving pictures work with Kitty. iTerm2's own format does not work, so `imgcat` shows nothing.

Each pane keeps up to 256 MB of pictures, counted unpacked, and drops the oldest first. One pane can show at most 176 different pictures at once, and panes side by side share that number.

## Settings

Vein reads `~/.config/vein/config.toml`, on a Mac too, or `$XDG_CONFIG_HOME/vein/config.toml` when that is set. The file is optional and Vein never writes to it. [docs/config.toml](docs/config.toml) lists every setting with its default.

```toml
font = "JetBrains Mono"
font_size = 14
theme = "nord"

[colors]
background = "#1e1e2e"
```

There are eleven themes: `dark`, `light`, `catppuccin-latte`, `catppuccin-mocha`, `dracula`, `gruvbox-dark`, `gruvbox-light`, `nord`, `solarized-dark`, `solarized-light` and `tokyo-night`. Colors under `[colors]` replace single colors of the theme.

Signs such as `->` and `!=` join into one when the font has ligatures, as Fira Code, JetBrains Mono and Cascadia Code do. Ubuntu has them as `fonts-firacode`, `fonts-jetbrains-mono` and `fonts-cascadia-code`. There is no setting to turn ligatures off. Pick a font without them instead, such as JetBrains Mono NL or Cascadia Mono.

A saved change shows within about a second. The font, the theme, `cursor_blink`, `copy_on_select` and `option_as_alt` change in every open pane. `shell` and `scrollback` count for new tabs and splits, `columns` and `rows` for new windows.

When something in the file is wrong, a bar at the bottom of the window says what, and Vein keeps the settings it had. At start it uses the settings that are fine.

## Work on it

`tools/test.sh` runs the unit tests, after `tools/build.sh`. `package.blood` pins Blood 0.0.25; `blood toolchain install 0.0.25` gets it.

`tools/bench/bench.sh` compares Vein with Alacritty and foot in a display without a screen:

```sh
tools/bench/bench.sh start 8       # start time and memory
tools/bench/bench.sh latency 1     # from a key press to the changed picture
tools/bench/bench.sh speed 3       # how fast it reads text
VEIN_SIZE=800x600 tools/bench/bench.sh latency 1
```

Run `tools/bench/get-sway.sh` once first. It unpacks sway and a few tools in `~/.cache/vein-tools` without installing them. The benchmark only works on Linux, so there is nothing to measure the Mac with yet. `VEIN_TRACE=1` makes Vein print when its window, fonts and first frame were ready.

`tools/ui-test/tabs.sh` presses the shortcuts and uses the mouse in the same kind of display, and checks what each step did. `closing.sh` next to it checks what closes the window, and `config.sh` edits the settings file while Vein runs. `themes.sh` reads colours off the screen, `links.sh` clicks on links with a fake opener, `images.sh` shows pictures, `ligatures.sh` compares a font with its twin without ligatures, `changed.sh` looks for old pixels that stay on the screen, also against a Vein that draws every frame whole (`VEIN_DRAW_ALL=1`), and `start.sh` checks which graphics drivers get loaded. Each takes about a minute or less:

```sh
tools/ui-test/build.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/tabs.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/closing.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/config.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/themes.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/links.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/images.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/ligatures.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/changed.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/start.sh
```
