This is a Blood package (`package.blood` and `.blood` files). Read [docs/plan.md](docs/plan.md) first.

- Run `blood guide` for syntax and `blood guide std` for signatures of the standard library.
- Run `blood check`, `blood lint` and `tools/test.sh` after edits.
- Build with `tools/build.sh` on Linux. A plain `blood build` takes any wgpu-native it finds in `/usr/local`, and that one uses 200 MB more graphics memory and opens the window later.
- Run `tools/ui-test/tabs.sh`, `sidebar.sh`, `dragging.sh`, `names.sh`, `info.sh` and `closing.sh` after a change to tabs, splits, shortcuts or the mouse, `keyboard.sh` and `keys.sh` after a change to shortcuts, `dead_keys.c` or a new Blood version, `search.sh` after a change to the search or a new Blood version, `config.sh` and `fonts.sh` after a change to settings or fonts, `emoji.sh` after a change to emoji or drawing, `signs.sh` after a change to `signs.c`, fonts or a new Blood version, `install.sh` after a change to `tools/install.sh`, `themes.sh` after a change to colours or drawing, `links.sh` after a change to links or the mouse, `images.sh` after a change to pictures, tabs or drawing, `ligatures.sh` after a change to fonts or a new Blood version, `changed.sh` after a change to drawing or a new Blood version, `start.sh` after a change to how the window opens or a new Blood version, and `buttons.sh` and `gnome.py` after a change to the mouse, `window_frame.c` or a new Blood version. The README has the commands.
- Every `tools/wgpu-*.patch` is one change to wgpu-native, with the reason at its top. After a change to one, or to drawing, run `changed.sh` with a few seeds too.
- `ui_shader.wgsl` is a copy of the shader in `ui`. After a new Blood version, copy `linux/shaders.wgsl.inc` from its `ui` package again when `start.sh` says they differ.
- The places of rows in the sidebar are in `tools/ui-test/lib.sh`, and most of these scripts read or click fixed places in the window. A change to the layout moves them all.
- `signs.c`, `dead_keys.c` and `window_frame.c` stand in for library functions that `ui` calls. After a new Blood version, check that `ui` still calls the same ones.
- `.github/workflows/check.yml` builds and runs the unit tests after a push. It names the Blood version and the commit of its installer, so change both along with `package.blood`.
- Measure with `tools/bench/bench.sh` before and after a change to the window loop or to drawing.
- `tools/compositor.sh` gives Vein its own folder for pinned tabs. Never start a test Vein without that, or it changes the user's pins.
- `changed_area.blood` has to count everything that can change a pixel. When Vein starts to draw something new, add it to `changed.sh`.
