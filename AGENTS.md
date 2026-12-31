# Vein

A small, fast terminal for Ubuntu and Apple Silicon Macs, written in **Blood**. [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) maps the code: read it before you move things. [docs/decisions.md](docs/decisions.md) has the reasons behind the code you're about to change, and [docs/plan.md](docs/plan.md) what comes next.

## Commands

```sh
scripts/install-toolchain.sh     # the pinned Blood, in a folder that all checkouts share
scripts/setup.sh                 # sway and what the window tests need, once. --gnome gets GNOME's window manager
scripts/build.sh                 # builds build/vein
scripts/check.py --quick         # everything but most window tests, and what GitHub runs
scripts/check.py                 # everything
scripts/test.sh                  # the unit tests and those of the C files
scripts/test-window.sh tabs keys # some window tests. --vein PATH tests another Vein
scripts/blood.sh check           # the pinned Blood with the right C compiler: also lint, show, guide
scripts/bench.sh latency 1       # Vein next to Alacritty and foot: start, latency or speed
scripts/bench-check.py --vs PATH # whether Vein got slower than another one
scripts/package.sh               # packs build/vein for a release, in dist/
scripts/site-pictures.sh         # takes the pictures for the documentation again
```

- Run `scripts/blood.sh guide` for the syntax of Blood and `scripts/blood.sh guide std` for its standard library.
- `check.py` skips what the computer can't do, and says so. Its output is in `build/log`.

## Rules

- **Never start a test Vein outside of `scripts/compositor.sh` or `scripts/mutter.sh`.** It changes the user's pinned tabs.
- The title of a pull request has to be a [conventional commit](https://www.conventionalcommits.org), such as `fix: ...`. It becomes the commit message and the line in the changelog.
- Keep the version in all files as it is, and don't write in `CHANGELOG.md`. Birgus changes both, and [docs/releasing.md](docs/releasing.md) explains how.
- Speed wins. A feature that measurably slows typing or start is fixed or dropped, so run `scripts/bench-check.py --vs` with the Vein from before a change to the window loop or to drawing.
- Before a pull request, run `scripts/check.py --quick` and the window tests for what you changed.
- A new check has to fail on a Vein without the change. `scripts/test-window.sh --vein PATH` runs it on one.
- `packages/layout` only calculates, `packages/project` only reads files, and `packages/saved_tabs` only reads and writes the pinned tabs. They get what they need from their caller.
- Code that needs neither `App` nor the window can be a package of its own. The rest belongs in a folder of `packages/vein`.
- A source file has at most 800 lines. Split a longer one by what its parts do.
- All C code is in `packages/vein_host`. Declare its functions in `host.blood` there, and add their names to `symbols` in `package.blood`.
- `changed_area.blood` has to count everything that can change a pixel. When Vein starts to draw something new, add it to `tests/window/changed.sh`.
- Vein has to start on Ubuntu 24.04, with glibc 2.39. `scripts/check-glibc.sh` fails when it needs a newer one, and names the functions.
- `scripts/build-shader.sh` writes `ui_shader.spv` and `ui_shader.sums`. Don't edit those.
- New measurements go to the end of [docs/measurements.md](docs/measurements.md). When they change the current state, measure Vein, Alacritty and foot again in the same runs and update "Today" at the top of that file and [docs/site/speed.mdx](docs/site/speed.mdx).
- For a newer Blood, follow the [steps in the architecture](docs/ARCHITECTURE.md#a-newer-blood).
- [docs/site](docs/site) has the pages for users. Change them together with a shortcut, a setting or anything else they describe, and give a new setting a row in [settings.md](docs/site/settings.md) and a place in [config.toml](docs/config.toml).
- Give actions in workflows as a full commit with the version in a comment. Pass titles, branch names and other outside text to shell commands in environment variables.

## What you may do on GitHub

You may push branches and open pull requests. Only the maintainer does these, also when your login could:

- approve workflow runs of outside contributors
- merge pull requests, and turn on auto-merge
- make tags and releases, and merge the pull request of a release
- change the settings of the repository. They're in [hemocyte/.github](https://github.com/hemocyte/.github).

Never push to `main`.

## Window tests

Each script in `tests/window` opens Vein in a display without a screen, presses keys, uses the mouse, and checks what each step did. Pictures of the window go to `build/window`.

| Run | After a change to |
|---|---|
| `tabs`, `sidebar`, `dragging`, `names`, `info`, `closing`, `ending` | tabs, splits, shortcuts or the mouse |
| `keyboard`, `keys` | shortcuts or `dead_keys.c` |
| `search`, `packing` | the search, `packing.blood` |
| `redraws` | `redraws.blood`, `drip.blood`, reading, or when a frame is drawn. It measures time, so it runs alone. |
| `config`, `fonts`, `themes` | settings, fonts, colours |
| `emoji`, `signs`, `ligatures` | emoji, `signs.c`, fonts |
| `links`, `clipboard`, `images` | links, copying and messages, pictures |
| `changed` | drawing. Run it with a few seeds. |
| `start` | how the window opens. It needs a graphics card. |
| `buttons`, `gnome` | the mouse or `window_frame.c` |
| `install` | `scripts/install.sh` |

- After a new version of Blood, run all of them.
- After a change to `vulkan_*.c`, also run Vein with Vulkan's validation layer and `VK_LAYER_VALIDATE_SYNC=1`, under Wayland and X11.
- `lib.sh` has the places of the rows in the sidebar, and most scripts read or click fixed places. A change to the layout moves them all.
- `VEIN_SOFTWARE=1` lets the processor draw. `VEIN_OWN_BUTTONS=1` shows the window buttons, and `check.py` runs `sidebar`, `dragging`, `names`, `info` and `changed` with them too. `VEIN_CONFIG_HOME` names a folder with settings.
- One with another seed: `scripts/lib/build-driver.sh`, then `VEIN_SIZE=900x600 scripts/compositor.sh tests/window/changed.sh build/vein 7`.
