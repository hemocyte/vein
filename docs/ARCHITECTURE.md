# Architecture

Vein is a terminal for Linux and macOS, written in Blood. Blood's `vt` reads what programs print, `pty` starts them, `ui` opens the window and draws, and `ui.terminal` is one pane. Vein has the tabs, the sidebar, the settings and the window loop, and C code for what `ui` doesn't do or does too slowly.

## Packages

`workspace.blood` lists the packages, pins the version of Blood, and grants the rights that `ui.terminal` passes on to `http`.

```
vein ─► layout
  ├───► project
  ├───► saved_tabs ─► layout, project
  └───► vein_host
```

| Package | What it does | What it may do |
|---|---|---|
| `packages/vein` | The app | Everything |
| `packages/layout` | Where panes, tabs and the rows of the sidebar are, and what is under the pointer | Only calculate |
| `packages/project` | The Git branch and the engine of the project that a folder is in | Read files |
| `packages/saved_tabs` | The file with the pinned tabs, which all windows share | Read and write files |
| `packages/vein_host` | All C code, and the declarations for it in `host.blood` | Call C |

`layout`, `project` and `saved_tabs` declare no rights. Blood then refuses them access to the system, but a function there can still ask its caller for it with `needs`. `scripts/style-lint.sh` fails when `layout` asks for anything, or the other two for more than files.

Settings are a folder of the app and not a package. They use the colours of `ui.terminal`, and that asks for the network and processes from every package that uses it, so a package of their own would be allowed all of that too.

## Folders in `packages/vein`

All of them share the namespace `vein`, so a function can move between files without a change to its callers. Only a method with `priv` can't be called from another file.

| Folder | What is in it |
|---|---|
| `packages/vein` | `main.blood` provides the services and starts the loop, `args.blood` reads the command line |
| `app` | `host.blood` is the window loop: it waits, reads the shells, handles events and draws. `pointer.blood` has what the mouse does. `drip.blood` and `redraws.blood` decide when it reads and draws. `closing.blood` asks before closing. |
| `panes` | `panes.blood` has the state of the window, `App`, and opens, splits, resizes and closes panes. `tabs.blood` does that for tabs, and says what of them is saved. `shell.blood` is the program behind a pane, `packing.blood` packs the history of hidden tabs, `versions.blood` asks the shell for the version of an engine. |
| `sidebar` | `naming.blood` gives a tab a name |
| `input` | `keys.blood` has the shortcuts, `shortcuts.blood` those from the settings, `links.blood` what a click opens |
| `look` | `view.blood` draws the sidebar and the panels, `background.blood` what is behind the text. `theme.blood`, `fonts.blood`, `emoji.blood` and `pictures.blood` are what they say. `changed_area.blood` finds the rows that changed. |
| `settings` | `config.blood` checks the settings, `config_file.blood` finds and reads the file |

Tests are next to the code, in files that end in `_tests.blood`.

## Outside the program

| Folder | What is in it |
|---|---|
| `scripts` | Building, checking, installing and measuring. `scripts/lib` has what only other scripts call. |
| `tests/window` | Tests that press keys and click in a real window without a screen. `lib.sh` has the helpers. |
| `tests/c` | Tests of the C files that need no window |
| `bench` | The benchmark, and `baseline.json` with the numbers to compare with |
| `packaging` | The menu entry and the icon, which `scripts/package.sh` adds to a release |

## The C code

`ui` calls libraries of the system, and Vein puts functions with the same names in front of some of them. After a new version of Blood, check that `ui`, `pty` and the standard library still call the same ones.

| File in `packages/vein_host` | Stands in for | Because |
|---|---|---|
| `vulkan_open.c`, `vulkan_draw.c`, `vulkan_window.c` | the 64 functions of wgpu-native that `ui` calls | wgpu-native is large and slow to start. These only do what `ui` needs, in the way it uses them. |
| `vulkan_draw.c` | `memset`, for Vein's own code | `ui` clears 4 MB of glyphs twice at start |
| `fast_start.c` | three functions of Fontconfig, and `fork` | `ui` looks up most fonts twice, and the shell can start before the window |
| `signs.c` | three functions of FreeType and HarfBuzz | `ui` looks for a missing sign in one other font only |
| `dead_keys.c` | five functions of libxkbcommon | `ui` types nothing after a dead key that can't be combined, and doesn't say which sign Ctrl+Shift with a key gives |
| `frame_wait.c` | two functions of libwayland | `ui` doesn't say when the compositor is ready. `window_frame.c` uses the listeners that this one sees. |
| `terminal_speed.c` | `cfgetispeed` and `cfgetospeed` | the standard library takes the versions from glibc 2.42, and Ubuntu 24.04 has 2.39 |

The other files are called by Vein:

| File | What it does |
|---|---|
| `changed_area.c`, `clear_color.c` | Tell the Vulkan layer which rows changed and which colour to clear the window to |
| `emoji.c` | Draws emoji in colour into a picture |
| `folder.c` | Finds the folder and the program in front of a terminal |
| `open.c` | Starts the program for a link, and asks the shell a question in the background |
| `read_ahead.c` | Reads from a shell on a second thread while text pours in |
| `window_frame.c` | Moves, resizes, hides and enlarges the window, and counts key presses |

A Mac builds without the Vulkan files and `terminal_speed.c`, because `ui` draws with Metal there.

## What Vein works around in Blood 0.0.28

- **wgpu-native.** `ui` asks the linker for it, although nothing calls it here. `scripts/lib/clang` lets the linker find an empty one in `scripts/lib/no-wgpu`. A plain `blood build` without `BLOOD_CC` doesn't link, or needs a real one that it never uses.
- **Its headers.** `ui` may not read headers from Vein's folder, so `scripts/install-wgpu-headers.sh` puts two in `/usr/local/include`.
- **The shader.** `ui_shader.wgsl` is a copy of the one in `ui`, and `ui_shader.spv` is that one compiled. When `ui` has another one, Vein opens no window and says why.
- **The window.** `ui` has no calls to move, resize, hide or enlarge it, and GNOME draws no title bar.
- **Keys.** `ui` doesn't say when its own Ctrl+Q repeats, and `window_frame.c` can only count key presses under Wayland. `ui` takes F11 for full screen before Vein sees it, and Cmd+Q on a Mac.
- **Dark mode.** `ui` doesn't report the one of the system on Linux.
- **Text.** `ui` has no room for signs in colour on Linux, and places all text from left to right, also Hebrew and Arabic.

An own copy of `ui`, as Switchblade has, could replace some of these files. Blood refuses a local copy of a package that its own packages use too: 0.0.25 did for `ui`, and 0.0.28 does for `vt`. So that copy would have to include or rename more than `ui`, and every new version of Blood would have to be merged by hand.

## A newer Blood

1. Change the version in `workspace.blood`, and the version and checksums in `scripts/toolchain.sh`. Run `scripts/install-toolchain.sh` and `scripts/blood.sh pkg update`.
2. Compare `linux/wgpu_linux.c` of the `ui` package with the one before. A new function doesn't link, but a new use of a known one can draw wrongly. When the shader reads something new for a whole frame, `FRAME_PARTS` in `vulkan.h` and `vulkan_buffer_kind` in `vulkan_open.c` change too. In `linux/fc_linux.h`, compare the questions for Fontconfig with those that `fast_start.c` answers ahead: a different one still finds the font, but searches for it again.
3. When `tests/window/start.sh` says that the shader differs, copy `linux/shaders.wgsl.inc` from `ui` to `packages/vein_host/ui_shader.wgsl` and run `scripts/build-shader.sh`. Don't add a notice to it, because `ui` needs the same text. That's in `THIRD-PARTY-NOTICES.md`.
4. Go through the first table under "The C code". Vein says so on standard error, and `start.sh` fails, when `ui` has more or less than 4 MB of glyphs.
5. Run `scripts/check.py` and `scripts/bench-check.py` on a computer with a graphics card.
