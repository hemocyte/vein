# Vein

A small, fast terminal for Ubuntu and macOS, written in [Blood](https://blood-lang.org).

This is a prototype: one window with tabs and splits. Settings aren't there yet. [docs/plan.md](docs/plan.md) has the decisions and the next steps.

## Build on Ubuntu

Needs Blood, Clang 19 or newer, and `unzip`.

```sh
sudo tools/install-ubuntu.sh   # graphics driver, libraries, and Alacritty and foot to compare with
sudo tools/install-wgpu.sh     # wgpu-native 29 in /usr/local, x86-64 only
blood build --release vein.main -o build/vein
build/vein
```

Log out and in once after the first script, so that you can use the graphics card. `build/vein -e htop` runs a command instead of your shell.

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

Closing a pane or the window ends its programs without asking. A click focuses a pane or a tab, and dragging the line between two panes resizes them. New tabs and splits start in the folder of the pane you were in. The tab bar shows from the second tab on.

A shortcut with nothing to do goes to the program: Alt+3 with two tabs, or Ctrl+Shift+Left in the leftmost pane.

## Work on it

`blood test` runs the tests. `package.blood` pins Blood 0.0.25; `blood toolchain install 0.0.25` gets it.

`tools/bench/bench.sh` compares Vein with Alacritty and foot in a display without a screen:

```sh
tools/bench/bench.sh start 8       # start time and memory
tools/bench/bench.sh latency 1     # from a key press to the changed picture
tools/bench/bench.sh speed 3       # how fast it reads text
VEIN_SIZE=800x600 tools/bench/bench.sh latency 1
```

Run `tools/bench/get-sway.sh` once first. It unpacks sway and a few tools in `~/.cache/vein-tools` without installing them. The benchmark only works on Linux, so there is nothing to measure the Mac with yet. `VEIN_TRACE=1` makes Vein print when its window, fonts and first frame were ready.

`tools/ui-test/tabs.sh` presses the shortcuts and uses the mouse in the same kind of display, and checks what each step did. `closing.sh` next to it checks what closes the window. They take about 25 and 15 seconds:

```sh
tools/ui-test/build.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/tabs.sh
VEIN_SIZE=900x600 tools/compositor.sh tools/ui-test/closing.sh
```
