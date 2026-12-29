# Plan

## Decisions

| Decision | Choice |
|---|---|
| Goal | A daily terminal |
| Base | A new app on Blood's `vt`, `pty` and `ui` |
| Pane | Start with `ui.terminal`, replace it if it is too slow |
| Speed target | Match or beat Alacritty on typing delay, start time and memory. foot is measured for comparison |
| Speed against features | Speed wins: a feature that measurably slows typing or start is fixed or dropped |
| Tabs and splits | Both |
| Tab bar | Only the sidebar, as in cmux. Nothing shows the tabs when it is hidden |
| Pinned tabs | Bring back their name, folders and splits, with new shells. Printed text is never saved |
| Images and ligatures | In the first version |
| Systems | Ubuntu and Apple Silicon Macs |
| Config | One TOML file that reloads when saved |

Never: AI, accounts, telemetry, plugins, a settings window, an SSH client.

## Prototype results, 28 December 2026

Medians on an Intel i5-9500T with UHD 630 graphics, Ubuntu 26.04, a 1920x1080 display without a screen at 60 Hz. Vein 0.1.0 with Blood 0.0.25, Alacritty and foot from Ubuntu's packages. Keys were simulated, so keyboard and monitor delay are not in these numbers.

| | Vein | Alacritty | foot |
|---|---|---|---|
| Typing delay, full screen, ms | 5.8, now 4.5 | 4.7 | 3.3 |
| Typing delay, 800x600, ms | 4.2 | 3.4 | 3.3 |
| Start, ms, before "Start time" below | 147 | 84 | 20 |
| Memory, MB, before "Start time" below | 80 | 68 | 10 |
| Memory after 60 MB of text, MB | 94 | 127 | 20 |
| Graphics memory, MB | 253 | 28 | 0 |
| Plain text, MB/s | 162 | 58 | 88 |
| Coloured text, MB/s | 69 | 65 | 98 |
| Unicode text, MB/s | 65 | 79 | 51 |

The typing delays were measured again after the background fix below, 100 key presses each. Before it, Vein took 8.9 and 4.8 ms.

Start times vary: Vein's median was between 119 and 147 ms over three runs, and Alacritty's 70 and 84 ms over two. All of them are warm starts. The very first launch took 557 ms to open the window. Text speed is the median of three rounds, and Vein's plain text ran between 130 and 179 MB/s.

What takes the time:

- Vein hands over a finished frame about 1.7 ms after a key arrives. The rest of the typing delay comes after that and grows with the window. See "Cause of the typing delay".
- About 80 of the first 110 ms go to `ui` opening the window. Fixed in part, see "Start time".
- wgpu-native reserves graphics memory in large blocks. Only a changed build avoids it. Fixed, see "Start time".

### Cause of the typing delay

Two things explain the whole gap to Alacritty, and both grow with the window:

1. **The background, fixed on Linux.** The pane drew it as one rectangle over the whole window, through `ui`'s general shader for rounded corners, borders and shadows. A frame then takes the graphics card 5.0 ms. It takes 1.5 ms when the window is cleared to the background colour instead.
2. **The changed area, fixed under Wayland.** `ui` reports the whole window as changed on every key, so the desktop redraws all of it. Alacritty and foot report a small area around the cursor. See "Changed rows".

Full screen, medians, all variants in rotating order over four rounds:

| | Typing delay, ms |
|---|---|
| Vein before the fix | 8.9 |
| Without the rectangle (`pane.bg_alpha = 0`, `ui` unchanged) | 5.7 |
| Without the rectangle, and only the top 40 pixels reported as changed | 4.6 |
| Alacritty | 4.7 |

At 800x600, both changes took Vein from 4.8 to 3.5 ms, against 3.2 ms for Alacritty. Only the order within one table can be compared: runs at other times differed by up to 1.7 ms for the same program.

The first fix left the rectangle out when the background was the colour that `ui` clears the window to. Since the themes, Vein never uses the rectangle, and since the panels it chooses the colour of the clearing itself. See "Themes" and "Panels".

The test forced the smaller area from outside with a shim. wgpu-native has no call for it. The Intel driver does offer it, as `VK_KHR_incremental_present`. The clock of the graphics card wasn't fixed, because that needs root.

Known gaps:

- The first key of a brand new simulated keyboard can get lost, in Vein (1 of 20) and in foot (3 of 20). With one lasting keyboard no key was lost. Check it with a real keyboard.

## Tabs and splits

`layout.blood` works out where panes go and does nothing else, `panes.blood` opens, closes and focuses them, `keys.blood` has the shortcuts. Decisions:

- Panes without the focus are not dimmed. `ui` dims with a rectangle over the pane, and a rectangle that size is what made typing slow before. With more than one pane, the focused one has an edge in the colour of the cursor, and the others have a hollow cursor.
- Panes in hidden tabs still read their output, but Vein updates them at most four times a second.
- `ui` closes the window on Ctrl+Q on Linux. Vein passes that key to the program and closes on Ctrl+Shift+Q. This only works under Wayland: `ui` does not report modifier keys under X11, so Ctrl+Q still closes there.
- Holding a shortcut down repeats moving between panes and tabs, but opens or closes only one.

Typing delay while the other pane prints without end, full screen at 60 Hz, medians of 60 key presses, all in rotating order:

| | Typing delay, ms |
|---|---|
| First version | 37.6 |
| Panes without the focus redrawn at most every 33 ms | 20.0 |
| And their output waits up to 3 ms while a key is being answered | 15.7 |
| Two separate foot windows, one printing | 12.0 |

The first row comes from an earlier run than the others. `ui` builds a frame and then waits until the screen can take it, so a letter typed during that wait goes out one frame later. With an idle split, or with one pane, typing is as fast as before. Start time, memory and text speed did not change beyond the noise of the measurement.

Not tried yet: a Mac, a real Ubuntu desktop, a real keyboard and mouse. On a Mac, `folder.c` has its own code to find the folder of a program.

## Settings file

`config.blood` knows the settings and checks them, `config_file.blood` finds and reads the file. Decisions:

- Vein looks at the file's time, size and number once a second instead of using a file watcher of the system. That works through links and for editors that replace the file, and needs no code of its own for a Mac.
- A file counts only after it stayed the same for 0.1 seconds, so a half written one is never read.
- A file with a mistake changes nothing in a running Vein. The message is in the window, because nobody sees the error output of a program started from the desktop.
- A shell that doesn't exist is ignored. Otherwise the window would close at once and the setting could not be fixed from Vein.
- Shortcuts are in the table `[keys]`, see "Own shortcuts".

With a settings file, start time and typing delay are the same as before: 141 against 144 ms, and 5.7 ms for both.

## Themes

`theme.blood` has the themes and the user's own colours, `background.blood` fills in the background. Decisions:

- The background is two triangles, or nothing when it is the colour that `ui` clears the window to anyway. The shader for triangles does almost no work per pixel, unlike the one for rectangles. Full screen, medians of 100 key presses in rotating order:

  | | Typing delay, ms |
  |---|---|
  | Before themes | 5.68 |
  | Theme `dark`, nothing to fill | 5.75 |
  | Theme `nord`, two triangles | 5.76 |
  | Alacritty | 4.62 |

- The colour values come from github.com/mbadolato/iTerm2-Color-Schemes, except for `dark` and `light`, which are `ui`'s own, and `moss`, which was made for Vein.
- Selected text gets a quarter of the text colour mixed into its background, because the selection colours of many themes need another text colour too.
- The sidebar and messages always keep enough contrast, also when the user's colours don't.
- Themes don't follow the system's dark mode. `ui` does not report it on Linux.

## Links

`ui` finds the links and reports a click on one. `links.blood` decides what to open, `open.c` starts the opener. Decisions:

- Only `http`, `https`, `mailto` and `file` addresses open. The address goes to the opener as one argument and never through a shell.
- The text can come from another computer, so a link never runs a program. A `file` address that names another computer is refused, because the same path here is a different file.
- `ui` opens links in programs with the mouse only on Super+click, which moves the window on Ubuntu. Vein turns Ctrl+Shift+click into that.
- Vein doesn't wait for the opener. It looks once per loop pass whether it has ended, and shows a message when it failed within ten seconds. The opened program keeps running when Vein closes.
- The hand pointer shows only while a click would open the link.
- Jumping to a line needs a setting for the editor, because `xdg-open` and `open` can't pass one on. Not built.

Typing delay full screen, medians of 100 key presses: 5.72 ms before, 5.71 ms after.

Not tried yet: a Mac, and a real browser on the Ubuntu desktop. Under Wayland the browser may open the page without coming to the front, because Vein does not pass on the permission for that.

## Pictures

`vt` reads the pictures and `ui` decodes and draws them. `pictures.blood` shares the room between panes. Decisions:

- `ui` holds 256 pictures per window and lets every pane take 224 of them. After two panes had shown many, a third or a new tab showed none. Vein divides the room between the panes on screen.
- Hidden tabs keep their pictures loaded until the room is needed. Dropping them right away made coming back take 26 ms for a full HD picture and 130 ms for 12 megapixels, against 4 ms now.
- `ui` keeps 64 MB of pictures per pane, and one photo of 12 megapixels takes 48. Vein raises that to 256 MB. Kitty allows 320.
- `ui` draws Sixel but doesn't say so to programs that ask. Vein adds it to the answer.
- Vein sets `TERM_PROGRAM` and removes the variables of other terminals, such as `VTE_VERSION`. Otherwise programs believe they run in the terminal that Vein was started from.
- iTerm2's format is left out: `vt` doesn't read it, and `chafa` and most other programs can use Kitty or Sixel.

Typing delay full screen, medians of 100 key presses: 5.73 ms before, 5.72 ms after, 6.54 ms next to a full HD picture. Start time and memory without pictures did not change. Tried with `chafa`, `img2sixel` and pictures made by the test. Not tried: a Mac.

## Ligatures

`ui` hands every stretch of text in one style to HarfBuzz as a whole, so fonts with ligatures work without any code in Vein. Fira Code, JetBrains Mono and Cascadia Code were tried. Signs of different colours don't join, and neither do signs under the cursor.

- There is no setting to turn them off. On Linux `ui` can't change the features of a font, and the fonts have twins without ligatures.
- A screen full of code types in 6.70 ms with JetBrains Mono and 6.38 ms with JetBrains Mono NL, medians of 100 key presses. That is the price of the font, and the default font doesn't have ligatures. Printing 20 MB of code takes 0.33 to 0.43 seconds with either.

## Changed rows

Vein tells the desktop which rows of the window changed, so that it redraws only those.

| Medians | Before | After | Alacritty |
|---|---|---|---|
| Full screen, 400 key presses, ms | 5.64 | 4.52 | 4.64 |
| 800x600, 100 key presses, ms | 3.75 | 2.35 | 2.11 |

- `changed_area.blood` cuts the window into strips of 8 points. Each strip gets a hash of everything that `ui` is about to draw in it. Strips with another hash than in the last frame are the changed rows, in at most four bands. Smaller areas than whole rows gained nothing.
- The difference to Alacritty is smaller than the noise. In a later run of 100 key presses Vein took 4.08 ms and Alacritty 3.41 ms.
- A strip that is left out by mistake keeps old pixels on the screen. Anything uncertain therefore redraws the whole window: another size, scale, theme or font, shadows, moving text, or a frame that never reached the screen. Pictures always count as changed, except the sheet with emoji.
- Vulkan has an official way to pass the rows on, `VK_KHR_incremental_present`, but wgpu-native doesn't use it. `tools/wgpu-native.patch` adds it, with one new function, `veinSetChangedRows`. The first version instead replaced a function of libwayland-client inside Vein's own program. Typing is as fast either way.
- When the driver doesn't have it, as on a Mac, or when Vein is built with the official wgpu-native, the whole window is marked and Vein stops comparing after the second frame.
- Under X11 the rows arrive too, tried with Xwayland in the test display. Typing took 5.7 ms there against 5.9 ms before and 7.0 ms for Alacritty, 100 key presses each. So the gain there is small.
- `changed.sh` looks for old pixels after random output and after many kinds of change, also at 150% and 200%. It fails on a copy of Vein that forgets one strip.
- The comparison takes 0.07 to 0.2 ms for a full screen of about 2,000 words that each have their own colour.

Not tried: old pixels under GNOME's compositor, an AMD or Nvidia card, a real X11 desktop, a Mac, an input method. The Mac still redraws the whole window.

## Start time

This is from before "Fine-tuning", which took the start from 55 to 24 ms and changed wgpu-native further.

| Medians of 40 starts | Before | After | Alacritty |
|---|---|---|---|
| Start, ms | 149 | 87 | 86 |
| Memory, MB | 73 | 29 | 61 |
| Graphics memory, MB | 253 | 67 | 28 |
| Memory after 60 MB of text, MB | 94 | 43 | 121 |

The same program varies by 20 ms between runs, so only the order within one run can be compared. The first column of the last row is from the prototype.

**Only the drivers that fit.** The Vulkan loader loaded all nine drivers that Ubuntu installs. `fast_start.c` picks the ones for the graphics cards on the PCI bus, and sets the loader's own variable for that while the window opens. With a card from another maker than Intel, AMD or Nvidia, or no card, Vein loads all drivers as before. When the chosen ones can't open a window, it tries again with all of them. The variables of the Vulkan loader, such as `VK_DRIVER_FILES`, still count. The font settings are read on a second thread meanwhile, which saves up to 5 ms.

**Our own wgpu-native.** `tools/build-wgpu.sh` builds version 29.0.1.1. It began with three differences, and "Fine-tuning" has the later ones:

- One changed line, `MemoryHints::MemoryUsage`. The official library reserves 192 MB of graphics memory at start, and Linux clears all of it during the first frame. It has no setting for this. Ours reserved 12 MB after this change.
- It passes the changed rows to the driver, see "Changed rows". That is about 100 lines in `wgpu-hal`, the part of wgpu that talks to the driver.
- Only Vulkan and WGSL. The official library also loads OpenGL, which `ui` never uses.

The library is part of the `vein` program, which grew from 4 to 8 MB. Nobody has to install it. The two header files still go to `/usr/local/include`, because Blood 0.0.25 doesn't let `ui` read headers from Vein's folder.

A new Blood version can need another wgpu-native. Then make the patches fit it, and change the versions, the commit and the checksums in `tools/build-wgpu.sh` and `tools/install-wgpu-headers.sh`. wgpu-native and the Rust packages in it have MIT, Apache and similar licences, and their texts have to come along when Vein is given to others.

`start.sh` checks which drivers and libraries get loaded, and the fallback. Not tried: AMD, Nvidia, a computer with two cards, ARM. Nothing changes on a Mac, where `ui` uses Metal.

What is left of the start: about 12 ms for the shaders and pipelines of `ui`, and 10 ms for opening the graphics card.

## Fine-tuning

Four rounds, one each for start, memory, typing and text, 28 December 2026. Medians, and the programs in one row always took turns in the same runs:

| | Before | After | Alacritty |
|---|---|---|---|
| Start, ms | 56 | 24 | 66 |
| Start after a pause, ms | 66 | 33 | 100 |
| Typing delay, full screen, ms | 2.79 | 2.06 | 2.64 |
| Typing delay, 800x600, ms | 2.14 | 1.99 | 2.01 |
| Memory, MB | 29 | 21 | 59 |
| Memory after 60 MB of text, MB | 43 | 35 | 119 |
| Graphics memory, MB | 67 | 32 | 28 |
| Plain text, MB/s | 185 | 317 | 58 |
| Coloured text, MB/s | 71 | 200 | 65 |
| Unicode text, MB/s | 64 | 173 | 79 |

One core was kept busy during these runs. Otherwise the processor falls asleep between two starts or key presses, and the same program varies by 16 ms in start time and 1 ms in typing. With it, two copies of one program differ by about 1 ms and 0.05 ms. "Start after a pause" is without it. The typing delays in the sections above were measured the old way, so don't compare them with these.

**Start.** The graphics card opens on another thread while Vein reads its settings, and so do the shader, the pipelines and the first setup of the window images. The usual fonts are looked up early and the answers kept, because `ui` asks for most of them twice. A newer Intel card needs only one of Mesa's two Intel drivers.

- For this Vein has a copy of `ui`'s shader, `ui_shader.wgsl`. When it differs from the one in `ui`, Vein uses that one and opens 5 ms later. `start.sh` reports it.
- What is left is mostly the Vulkan loader and driver, 10 ms, and `ui`'s first frame, 5 ms.

**Memory.** Mesa's Intel driver no longer takes blocks of graphics memory ahead (`ANV_DEBUG=no-slab`, only while the window opens). Every buffer and texture has its own memory. The buffers and the glyph texture of `ui` start small and grow. The heap goes back to the system when a pane closes.

- Without `no-slab`, `wgpu-own-memory.patch` takes more graphics memory than it saves. The two belong together.
- `wgpu-growing.patch` is the largest one. It counts on `ui` writing each buffer from its start, before the pass that uses it.

**Typing.** Vein draws only the changed rows, on top of the last picture in the same window image, and leaves out text outside of them. The window has three images instead of four with Mesa, which is the least that Mesa allows for the way `ui` presents. Three were only tried in a display without a screen. If output stutters on a real desktop, remove `wgpu-three-images.patch`, for 8 MB of graphics memory.

**Text.** `ui` waits up to 17 ms when a frame comes too early, and nothing got read in that time. Vein now reads on until the compositor is ready (`frame_wait.c`, Wayland only). While text pours in, a second thread reads ahead (`read_ahead.c`, Linux only). Most of the time that is left goes to `vt`.

Tried and left out:

| | Result |
|---|---|
| One thread per pipeline | 1.5 ms slower start, 2 MB more memory |
| Fewer heaps for malloc, trimming the heap after start | Less than 0.5 MB |
| Mailbox instead of FIFO | No faster, and needs a fourth image |
| Two window images | 8 MB less, but Mesa doesn't allow it |
| `--opt 3`, thin LTO, huge pages, other read sizes, PGO for wgpu-native | No gain |
| Full LTO | Unicode text 5 to 8% faster. Needs `ld.lld` |
| PGO for Vein | 1.8 MB less memory, same speed. Needs a profile of 1.1 MB in the repo |
| `--opt s` | 1 MB less memory, Unicode text 3 to 6% slower |

Blood builds for processors with AVX2 unless `BLOOD_CPU=generic` is set, so Vein doesn't run on most Intel processors from before 2013 and some cheap ones after that. The generic build reads Unicode text 7% slower.

Also checked by hand: a window that nobody can see uses as little processor time as before, also while text pours in. Under X11, tried with Xwayland in the test display, 18 very full screens look the same as before and no old pixels stay.

Not tried: AMD, Nvidia, two cards, older Intel cards, ARM, drawing under GNOME, a real X11 desktop, a Mac. A photo of 12 megapixels still takes 48 MB until its tab closes.

## Sidebar and pinned tabs

`sidebar.blood` works out where the rows are and what they say, `pins.blood` reads and writes the file, `git.blood` finds the branch, `naming.blood` lets the user name a tab. What tabs do is in `panes.blood`. Decisions:

- A pinned tab without shells sleeps. It has its splits and folders, but no panes. After a start all pinned tabs sleep, so ten of them cost no shells and no memory to speak of. The tab in front is never a sleeping one, and the window closes when no tab is awake.
- Vein starts with a new tab in the folder it was started from, not in the pinned tab from last time. So `vein` in a folder and `vein -e` do what they always did.
- Every window is a program of its own, and all of them have the pinned tabs. A window saves only what it changed: under a lock it reads the file again and merges. It never waits for the lock, but tries again 10 ms later.
- The file is saved right after a change, so a crash loses at most the last second. Vein replaces it in one step, but doesn't wait for the disk, because that can take long.
- A damaged file is renamed to `tabs.json.damaged`, or `.damaged-2` when that exists. Vein never writes over a file that it can't read. A single tab that it can't read stays in the file, with a message at start.
- The file can be a link, and Vein writes to where it leads. A folder that Vein makes for it is readable for the user only.
- When a folder is missing or can't be entered, the shell starts in the home folder. The saved folder stays until the shell goes to another one, because a drive may only be away for now.
- The splits are saved as a list in which every split comes before its two sides. Such a list can't have a circle in it, whatever the file says.
- Vein reads the folder and the branch 0.1 seconds after a pane printed something, at most once a second. It doesn't for a tab that isn't pinned while the sidebar is hidden, unless the tab is in front and `info_bar` is on. The branch comes from `.git/HEAD`, because starting `git` takes longer. When one changes, Vein reads the branch of every tab again, also of the sleeping ones, and it does so after the first frame and when the window gets the focus. A checkout in another program shows only then. A folder on a network drive that doesn't answer would hold Vein up during such a reading.
- A name that the user gave is kept apart from the title that programs set, so an empty name brings the title back. Pressing Enter on the title as it is makes no name of it.
- While a tab is being named, no key reaches its shell, and its panes don't have the focus. The field itself comes from `ui` (`TextField`), but Vein draws it, with a cursor that doesn't blink. A tab is found again by its `id`, because its place in the list can change meanwhile.
- Output in the first half second after leaving a tab doesn't count as new. Many programs draw once more when they lose the focus.

The numbers are from before the panels. Medians against the version without a sidebar, measured as under "Fine-tuning":

| | Before | Hidden, no pins | Open, ten pinned tabs |
|---|---|---|---|
| Start, ms | 23.9 | 23.8 | about 4 more |
| Typing delay, full screen, ms | 2.09 | 2.09 | 2.17 |
| Memory, MB | 21 | 22 | 23 |
| Plain text, MB/s | 324 | 322 | 325 |

An idle window uses no measurable processor time in any of the three.

Moving tabs by dragging and another width came later. See "Daily use".

## Panels

The look of the window: the sidebar and the panes on a darker ground, with 8 points around and between the panes. `layout.blood` works out the places, `background.blood` draws the panels, `theme.blood` works out the colours of everything around them (`chrome_for`). Decisions:

- The window is cleared to the colour of the panels, and Vein draws the ground around them and the corners on top. Clearing costs the graphics card nothing. The first version cleared to `ui`'s grey and filled the ground and the panels, and a frame that redraws the whole window took 1 ms longer.
- `ui` always clears to its own grey. `clear_color.c` changes that, through an option of the linker in `tools/clang-wgpu`. On a Mac, or without the option, Vein fills everything itself.
- A pane whose program set another background is filled on its own.
- The ground, the rows and the edge come from the background and the text colour of the theme. So every theme has them, and so do the user's own colours. The text on them always keeps enough contrast.
- `ui` asks the desktop for a title bar, which GNOME doesn't draw, and it can't move, resize, hide or enlarge the window. `window_frame.c` sends those requests itself. It finds the window by looking at the listeners that `ui` adds. Vein shows its own buttons only when nobody draws a title bar.
- The 8 points around the panels resize the window there. At the top only the outer 3 do, because the rest is what one moves the window by when the sidebar is hidden. Other programs have an invisible border outside of the window for this, but `ui` can't make one.
- The other sides never move the window. Otherwise a selection that starts beside the text would pull an enlarged window out of full size.
- An enlarged window has no sides to drag, and one in half of the screen only the free one.
- The shell hears of the new size when the drag pauses, so a program isn't redrawn a hundred times. That is how `ui` does it.

Medians in ms unless noted, 1920x1080, measured as under "Fine-tuning". Two copies of one program differ by about 0.1 ms in typing:

| | Before | Panels |
|---|---|---|
| Typing, sidebar hidden | 2.02 | 2.10 |
| Typing, sidebar open, ten pinned tabs | 2.10 | 2.12 |
| Typing, two panes | 2.08 | 2.14 |
| Whole window redrawn, sidebar hidden | 2.81 | 2.88 |
| Whole window redrawn, sidebar open | 3.02 | 3.05 |
| Start, sidebar hidden | 23.8 | 24.0 |
| Start, sidebar open, ten pinned tabs | 31.4 | 30.7 |
| Plain, coloured and Unicode text, MB/s | 314, 192, 170 | 311, 189, 168 |
| Memory, hidden and open, MB | 21.8, 23.1 | 22.3, 23.0 |
| Graphics memory, MB | 31.9 | 31.9 |

No single difference in typing is larger than the noise, but all of them were slower in that run, so a key press may take about 0.05 ms longer. In two later runs of the finished version, with the sidebar open, it was 0.02 ms faster and 0.03 ms slower. The window buttons made no difference.

Resizing changed neither the start nor the typing delay.

Not built: round corners of the window itself. Tested in GNOME's window manager without a screen (mutter 50.1, `gnome.py`), but not in the whole GNOME desktop. Not tried: X11, a Mac.

## Next

1. Run Vein on the Ubuntu desktop and the Mac. On GNOME, check the window buttons, moving and resizing the window, and whether typing leaves old pixels behind.

## Daily use

What daily use on Ubuntu needed. It was tested without a screen, and not yet used on a real desktop:

- **Installing.** `tools/install.sh` copies the program to `~/.local/bin` and adds a menu entry and an icon. It puts each file there in one step, so an open window goes on and never sees half a file. `ui` names the window `vein`, and the menu entry has to have the same name for the dock to put the two together.
- **Emoji.** `ui` marks emoji for its Mac side to draw, and on Linux it only has room for letters of one colour. So `emoji.c` draws each emoji once from the system's emoji font into a sheet, and `emoji.blood` swaps the marks in a finished frame for parts of that sheet. The sheet counts as one of the 256 pictures that `ui` allows. The font is opened with the first emoji and not at start. Emoji in the names of tabs go the same way, except single ones such as 🐿 that are text by default. Those, and all emoji in the field for a new name and in the search, have one colour.
- **Bold and italic.** `ui` finds a font only by its exact name. `fast_start.c` asks Fontconfig which files have the four faces and gives `ui` those names. Fontconfig also offers faces that it makes up, with an order to draw them thicker or slanted. Those are refused, because `ui` ignores the order.
- **Danish keyboard.** Letters, the signs behind AltGr and dead keys worked. One thing did not: a dead key and then a key that it can't be combined with typed nothing. `dead_keys.c` changes that, by standing in for four functions of libxkbcommon.
- **Closing.** Vein asks when the program in front of a terminal is not the shell. It checks only at that moment. The question is a line at the bottom and not a dialog, so that nothing can stand in the way of typing. `ui` doesn't say when Ctrl+Shift+Q repeats, so `window_frame.c` counts the real key presses. Under X11 and on a Mac nothing counts them, and there holding the shortcut may answer the question.
- **Ending shells.** Vein puts `/dev/null` in the place of its end of the terminal, so the system sends the hangup that every shell knows. bash and zsh then save their history, and jobs under `nohup` go on, like any other program that ignores the hangup. The shell gets two seconds, without holding the window up, and then Vein kills it. Vein asks when it wakes up, at most four times a second and at least about once, whether the shells still run, because a job in the background can keep the terminal open after `exit`.
- **Full queues.** 4 MB wait for a program that doesn't read. What doesn't fit after that is dropped with a message, and the program goes on.
- **A desktop that goes away.** `ui` then asks to close only once. With a program running, Vein asked back in a window that no longer existed, and stayed behind forever. Now it closes without a question when the window can't take a new title any more.
- **Insert.** `ui` drops that key on Linux. `dead_keys.c` turns it into a sign for private use, and `host.blood` turns that back into the key.
- **Search.** It starts at the newest match, because that is nearly always the one meant. `ui` starts at the oldest, so `panes.blood` steps back once after each change of the text, and swaps Enter and Shift+Enter.
- **Dragging.** A tab moves as soon as the pointer is over another row, so there is no shadow of it to draw. A pinned tab can't be dragged out of its group, because the pin is what makes it come back. With two windows, the order of the one where a tab was dragged wins.

Before and after, medians, the same font in both, two copies of each in alternating order:

| | Before | After |
|---|---|---|
| Start, ms | 25.4, 25.3 | 23.2, 23.4 |
| Typing delay, full screen, ms | 2.24, 2.16 | 2.12, 2.13 |
| Plain text, MB/s | 305, 309 | 308, 315 |
| Coloured text, MB/s | 188, 182 | 183, 184 |
| Unicode text, MB/s | 189, 187 | 189, 194 |
| Memory, MB | 22.2 | 22.3 |
| Graphics memory, MB | 31.9 | 31.9 |

Only the start differs by more than two copies of one program do. In an earlier run, typing took 2.31 ms with ten emoji in the sidebar and 2.39 ms without them.

## Missing signs

`ui` looks for a sign that the font lacks in one other font, DejaVu Sans or else Noto Sans. `signs.c` stands in for three functions of FreeType and HarfBuzz and looks in every installed font. Decisions:

- Nothing happens until the first sign is missing in both fonts. Only then does Fontconfig sort all fonts, 0.2 ms here, and a font is opened when it has a missing sign.
- `ui` knows one number per glyph. Numbers from 65536 on mean a glyph of another font, which no real font reaches.
- Icons for private use come from a Nerd Font when one is installed, because other fonts use the same numbers for other pictures.
- A word in a script with joined letters, such as Hindi, is shaped as a whole by the font that has it.
- Hebrew and Arabic letters show, but from left to right and one per cell, because `ui` places all text that way.
- A single emoji without a partner, such as 🐿, is text by the rules of Unicode and one cell wide. Vein draws it in colour, and over two cells when the next one is empty.

## Own shortcuts

`shortcuts.blood` reads the table `[keys]` and compares key presses with it, before the usual ones in `keys.blood`. Decisions:

- `ui` handles copy, paste and search by itself. When the user moves one of them, Vein keeps its usual keys away from `ui`.
- Shift counts only when the shortcut names it, for signs such as `/`, because where a sign needs Shift depends on the keyboard. For letters and named keys it always counts.
- F11 can't be used, because `ui` takes it for full screen before Vein sees it. On a Mac the menu of `ui` has Cmd+Q, so that always closes the window.
- `copy = "ctrl+c"` copies a selection once and takes it away, so the next press stops the program.
- There is no list of the current shortcuts in the window. The settings file is that list.

## Checks on GitHub

`check.yml` builds Vein, runs `blood check` and `blood lint`, and runs the unit tests. Ubuntu runs after every push that changes more than Markdown files, the Mac only for `main` or by hand, because a private repo has 2,000 free minutes a month and one on a Mac counts as ten. The Mac passed for the first time on 28 December 2026. The window tests need a graphics card, which these computers don't have. Blood's installer and the two actions are pinned to a commit.

## Measured after missing signs and own shortcuts

Medians, the same font in both, two copies of each in alternating order:

| | Before | After |
|---|---|---|
| Start, ms | 23.5, 23.3 | 23.3, 23.4 |
| Typing delay, full screen, ms | 2.14, 2.11 | 2.08, 2.13 |
| Plain text, MB/s | 313, 309 | 321, 312 |
| Coloured text, MB/s | 181, 190 | 195, 186 |
| Unicode text, MB/s | 193, 195 | 192, 193 |
| Memory, MB | 22.6, 22.3 | 22.5, 22.5 |
| Memory after 60 MB of text, MB | 36.9, 36.6 | 39.0, 39.0 |

The last row grows because that text has signs the font lacks, and Vein now opens the fonts that have them. With plain and coloured text only, the difference is 0.5 MB. Typing on a full screen, 100 key presses each:

| | Before, ms | After, ms |
|---|---|---|
| Hindi, Thai, Chinese, runes and symbols, boxes before | 2.80 | 2.84 |
| Single emoji | 2.50 | 2.56 |
| Letters such as æ and é | 2.90 | 2.91 |

## Line with the engine and the branch

`engine.blood` finds the engine, `versions.blood` its version, and `view.blood` draws the line. Decisions:

- The files of the project tell the engine, because Rust and Go programs run under their own names. Only when the program in front is an engine itself does that one count. Vein looks at its file and not at its name, so `npm` is Node.
- The home folder doesn't count. Otherwise a stray `package.json` there would mark every folder below it.
- The line is there without a project too. Otherwise the pane would change its size with every `cd`.
- The user's shell gives the version, with `-ic` in the project's folder. Only its settings know which tools it has, and fnm chooses the version for each folder there. That took 0.09 seconds here, in the background, one question at a time and ten seconds at most. Vein ends an engine that hangs, also when its window closes. A small watcher does that when a crash or `kill -9` ends Vein: it reads from a pipe that only Vein holds open. The answer counts for ten minutes.
- `rustc` and `go` may not download a version for this. Other tools, such as Volta, might.
- A project must not get a program of its own started because the user opens its folder. rustup runs whatever `path` in `rust-toolchain.toml` points at, tried with 1.29.0, and asdf has something like it. So Vein reads the files with versions first, and doesn't ask when one of them could name a path. Blood takes only a version there.
- The folder, the engine and the branch are read as for the sidebar, 0.1 seconds after a pane printed something and at most once a second. This now happens for the panes on screen also when the sidebar is hidden. So a folder on a network drive that doesn't answer can hold Vein up there too.
- The colours are those that the engines use, made darker or lighter where they would be hard to read. Bun's own cream looks like plain text, so it gets pink.
- A click on the line focuses the pane. Its program hears nothing of the pointer there, except scrolling.

## Moving sidebar

The sidebar opens and closes in 0.13 seconds, fast at first. `slide_on` in `panes.blood` moves it before each frame.

- The rows stay in place, and the edge of the panes moves over them.
- The panes have the size that fits next to the whole sidebar all the time that it moves. Their programs hear of one new size, at the start when it opens and at the end when it closes, and no text is cut off.
- There is no setting for it, and it doesn't follow the desktop's setting for less movement.

Medians before and after both, two copies of each in alternating order:

| | Before | After |
|---|---|---|
| Start, ms | 23.5, 23.3 | 23.5, 23.5 |
| Typing delay, full screen, ms | 2.09, 2.11 | 2.09, 2.15 |
| Plain text, MB/s | 313, 305 | 321, 312 |
| Coloured text alone, ten rounds, MB/s | 168, 171 | 168, 171 |
| Unicode text, MB/s | 187, 193 | 194, 189 |
| Memory, MB | 22.2, 22.3 | 22.7, 22.6 |
