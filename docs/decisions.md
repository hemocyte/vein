# Decisions

What Vein does and why, with what was tried and left out. [architecture.md](architecture.md) says where things are, and [measurements.md](measurements.md) has the numbers.

## Goals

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

## Drawing fast

Two things explained the whole gap in typing to Alacritty, and both grew with the window:

1. **The background, fixed on Linux.** The pane drew it as one rectangle over the whole window, through `ui`'s general shader for rounded corners, borders and shadows. A frame then takes the graphics card 5.0 ms. It takes 1.5 ms when the window is cleared to the background colour instead.
2. **The changed area, fixed under Wayland.** `ui` reports the whole window as changed on every key, so the desktop redraws all of it. Alacritty and foot report a small area around the cursor. See "Changed rows".

Vein never draws that rectangle, and chooses the colour of the clearing itself. See "Themes" and "Panels".

Known gaps:

- The first key of a brand new simulated keyboard can get lost, in Vein (1 of 20) and in foot (3 of 20). With one lasting keyboard no key was lost. Check it with a real keyboard.

## Tabs and splits

`layout.blood` works out where panes go and does nothing else, `panes.blood` opens, closes and focuses them, `keys.blood` has the shortcuts. Decisions:

- Panes without the focus are not dimmed. `ui` dims with a rectangle over the pane, and a rectangle that size is what made typing slow before. With more than one pane, the focused one has an edge in the colour of the cursor, and the others have a hollow cursor.
- Panes in hidden tabs still read their output, but Vein updates them at most four times a second.
- `ui` closes the window on Ctrl+Q on Linux. Vein passes that key to the program and closes on Ctrl+Shift+Q. Under X11 this works since Blood 0.0.28, because `ui` reports modifier keys there too.
- Holding a shortcut down repeats moving between panes and tabs, but opens or closes only one.

`ui` builds a frame and then waits until the screen can take it, so a letter typed during that wait goes out one frame later. While another pane prints without end, that pane is therefore drawn at most every 33 ms, and its output waits up to 3 ms while a key is being answered. Typing then took 16 ms instead of 38.

Not tried yet: a Mac, a real Ubuntu desktop, a real keyboard and mouse. On a Mac, `folder.c` has its own code to find the folder of a program.

## Settings file

`config.blood` knows the settings and checks them, `config_file.blood` finds and reads the file. Decisions:

- Vein looks at the file's time, size and number once a second instead of using a file watcher of the system. That works through links and for editors that replace the file, and needs no code of its own for a Mac.
- A file counts only after it stayed the same for 0.1 seconds, so a half written one is never read.
- A file with a mistake changes nothing in a running Vein. The message is in the window, because nobody sees the error output of a program started from the desktop.
- A shell in the settings that doesn't exist is ignored. Otherwise the window would close at once and the setting could not be fixed from Vein.
- When the shell can't start, from the settings or from `$SHELL`, `/bin/sh` opens with a message, because it may be the only terminal to repair the shell with. Only the start itself shows whether it works, so Vein tries the shell again for every pane. `vein -e` has no such way out, because a shell is not what was asked for.
- Shortcuts are in the table `[keys]`, see "Own shortcuts".

## Themes

`theme.blood` has the themes and the user's own colours, `background.blood` fills in the background. Decisions:

- What needs a colour of its own is drawn with triangles, two for each rectangle. The shader for triangles does almost no work per pixel, unlike the one for rectangles.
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

Not tried yet: a Mac, and a real browser on the Ubuntu desktop. Under Wayland the browser may open the page without coming to the front, because Vein does not pass on the permission for that.

## Pictures

`vt` reads the pictures and `ui` decodes and draws them. `pictures.blood` shares the room between panes. Decisions:

- `ui` held 256 pictures per window, 1024 since Blood 0.0.27, and lets every pane take 224 of them. After two panes had shown many, a third or a new tab showed none. Vein divides the room between the panes on screen.
- Hidden tabs keep their pictures loaded until the room is needed. Dropping them right away made coming back take 26 ms for a full HD picture and 130 ms for 12 megapixels, against 4 ms now.
- `ui` keeps 64 MB of pictures per pane, and one photo of 12 megapixels takes 48. Vein raises that to 256 MB. Kitty allows 320.
- `ui` draws Sixel but doesn't say so to programs that ask. Vein adds it to the answer.
- Vein sets `TERM_PROGRAM` and removes the variables of other terminals, such as `VTE_VERSION`. Otherwise programs believe they run in the terminal that Vein was started from.
- A picture has to come as data. Programs can also send the path of a file, and Vein refuses that, because then text from another computer could find out which files are here and how large they are.
- iTerm2's format is left out: `vt` doesn't read it, and `chafa` and most other programs can use Kitty or Sixel.

Tried with `chafa`, `img2sixel` and pictures made by the test. Not tried: a Mac.

## Ligatures

`ui` hands every stretch of text in one style to HarfBuzz as a whole, so fonts with ligatures work without any code in Vein. Fira Code, JetBrains Mono and Cascadia Code were tried. Signs of different colours don't join, and neither do signs under the cursor.

- There is no setting to turn them off. On Linux `ui` can't change the features of a font, and the fonts have twins without ligatures.
- A screen full of code types in 6.70 ms with JetBrains Mono and 6.38 ms with JetBrains Mono NL, medians of 100 key presses. That is the price of the font, and the default font doesn't have ligatures. Printing 20 MB of code takes 0.33 to 0.43 seconds with either.

## Changed rows

Vein tells the desktop which rows of the window changed, so that it redraws only those.

- `changed_area.blood` cuts the window into strips of 8 points. Each strip gets a hash of everything that `ui` is about to draw in it. Strips with another hash than in the last frame are the changed rows, in at most four bands. Smaller areas than whole rows gained nothing.
- A strip that is left out by mistake keeps old pixels on the screen. Anything uncertain therefore redraws the whole window: another size, scale, theme or font, shadows, moving text, or a frame that never reached the screen. Pictures always count as changed, except the sheet with emoji.
- Vulkan has an official way to pass the rows on, `VK_KHR_incremental_present`, and `vulkan_window.c` uses it.
- When the driver doesn't have it, and on a Mac, the whole window is marked and Vein stops comparing after the second frame.
- Under X11 the rows arrive too, tried with Xwayland in the test display. Typing took 5.7 ms there against 5.9 ms before and 7.0 ms for Alacritty, 100 key presses each. So the gain there is small.
- `changed.sh` looks for old pixels after random output and after many kinds of change, also at 150% and 200%. It fails on a copy of Vein that forgets one strip.
- The comparison takes 0.07 to 0.2 ms for a full screen of about 2,000 words that each have their own colour.

Not tried: old pixels under GNOME's compositor, an AMD or Nvidia card, a real X11 desktop, a Mac, an input method. The Mac still redraws the whole window.

## Start time

**Only the drivers that fit.** The Vulkan loader loaded all nine drivers that Ubuntu installs. `fast_start.c` picks the ones for the graphics cards on the PCI bus, and sets the loader's own variable for that while the window opens. With a card from another maker than Intel, AMD or Nvidia, or no card, Vein loads all drivers as before. When the chosen ones can't open a window, it tries again with all of them. The variables of the Vulkan loader, such as `VK_DRIVER_FILES`, still count. The font settings are read on a second thread meanwhile, which saves up to 5 ms.

**Our own layer on Vulkan.** `ui` draws through wgpu-native, a large library in Rust. Vein has none of it. `vulkan_open.c`, `vulkan_draw.c` and `vulkan_window.c` have the 64 functions of it that `ui` calls, and do only what `ui` needs.

- `ui` still asks the linker for wgpu-native. `scripts/lib/clang` lets it find an empty one, `scripts/lib/no-wgpu/libwgpu_native.a`. The two header files still go to `/usr/local/include`, because `ui` reads them and Blood, still in 0.0.30, doesn't let it read headers from Vein's folder.
- The shader of `ui` is compiled ahead of time, into `ui_shader.spv`. `scripts/build-shader.sh` makes it again, and only that needs Rust. `ui_shader.wgsl` is the text it came from. `scripts/test.sh` fails when only one of the two files changed, and `start.sh` when the text isn't the one in `ui`.
- When `ui` has another shader than Vein, Vein says so and opens no window. Compiling the one of `ui` instead would need a compiler in the program, and the two can only differ after a new Blood version.
- The layer knows how `ui` draws: one pass per frame, seven pipelines, one texture with glyphs and one with emoji. A new version of `ui` that calls another function doesn't link. One that uses a known function in a new way can draw wrongly, and `changed.sh`, `images.sh` and `emoji.sh` are there to see it.
- When the graphics card stops, Vein says so. Before the first picture it also ends, because there would be no window to close.
- Vein only opens on a screen that takes 8 bits per colour in the order blue, green, red (`B8G8R8A8_SRGB`). Intel's driver and the one for the processor do, and others are untested. It doesn't open in other formats, such as those with 10 bits per colour that X11 can be set to.

`start.sh` checks which drivers and libraries get loaded, and the fallback. Not tried: AMD, Nvidia, a computer with two cards, ARM. Nothing changes on a Mac, where `ui` uses Metal.

## Fine-tuning

**Start.** Vein reads its settings first, because the font is in them. Then the graphics card opens on another thread while the shell starts, and so do the shader and the pipelines. The usual fonts are looked up early and the answers kept, because `ui` asks for most of them twice. A newer Intel card needs only one of Mesa's two Intel drivers.

- The shell starts before the window, because it needs longer. It gets the size from the settings, and at once the first size that the desktop gives the window. `vein -e` waits for the window, so that a command never runs without one. A shell whose window doesn't open is ended.
- `ui` clears its 4 MB of glyphs twice while Vein starts. `vulkan_draw.c` replaces `memset` for Vein's own code, and lets the system do it without touching that memory. It also asks Linux which rows have memory instead of reading them all.
- Without the shaders that the driver keeps from earlier starts, two threads make the pipelines.
- What is left: Vein's libraries take 1.3 ms, the Vulkan driver 6.5 ms with Fontconfig next to it, and the images of the window and the first frame 5 ms.

**Memory.** Mesa's Intel driver no longer takes blocks of graphics memory ahead (`ANV_DEBUG=no-slab`, only while the window opens). What one frame sends to the card is in one block of 256 KB that grows, and so does the texture with glyphs, which starts with 256 of its 2048 rows. The heap goes back to the system when a pane closes.

- Histories are packed. `ui` does that after three quiet seconds, and in a hidden tab eight later. `packing.blood` packs a hidden pane half a second after its last output, one page at a time while there is nothing else to do, and one that goes on printing every three seconds. The panes on screen are left to `ui`, because searching a packed history takes longer.
- `vt` works out the room for a history once, from the first width of the pane, and for 240 columns at most. The first tab starts in the size from the settings, so in a full-screen window it kept 4,500 of 10,000 lines. Vein now makes the room larger when a pane gets wider, and asks for more lines above 240 columns.
- While nothing is drawn, Vein frees the graphics memory that the last frames left behind.
- `vulkan_draw.c` counts on `ui` writing each buffer from its start, before the pass that uses it.

**Typing.** Vein draws only the changed rows, on top of the last picture in the same window image, and leaves out text outside of them. The window has three images instead of four with Mesa, which is the least that Mesa allows for the way `ui` presents. Three were only tried in a display without a screen. If output stutters on a real desktop, ask for one image more in `vulkan_window.c`, for 8 MB of graphics memory.

**Text.** `ui` waits up to 17 ms when a frame comes too early, and nothing got read in that time. Vein now reads on until the compositor is ready (`frame_wait.c`, Wayland only). While text pours in, a second thread reads ahead (`read_ahead.c`, Linux only). Most of the time that is left goes to `vt`.

- A program that prints word by word, as compilers do, woke Vein up to 100,000 times a second. `drip.blood` notices that, and Vein then reads once a millisecond (Linux only).
- A program often draws one picture with several writes. When the output looks unfinished, `redraws.blood` lets the frame wait up to 1 ms for the next write, and 4 ms at most.
- In a flood of pictures marked with mode 2026, the last finished one in each read is shown.
- For a second after a key, panes without the focus are read for 0.3 ms at a time, so that the next key doesn't wait for them. They are also shown only every 100 ms then instead of every 33, because a letter that comes while the screen takes such a frame has to wait for the next one.

**Idle.** `ui` made a frame for every blink of the cursor, also of a steady one. Vein now lets it blink only when a program asks for that, so a quiet window draws nothing. After sending a frame, `ui` asks the driver whether it is done, which costs a fifth of a key. The answer is always no, so `vulkan_draw.c` doesn't pass the question on.

Tried and left out:

| | Result |
|---|---|
| Packing the history of a pane on screen while it prints | 42 to 23 MB, but a search letter takes 25 ms instead of 14 and a new font size 22 instead of 10 |
| 30 frames a second for steady output | 27 to 40% less processor time, but text comes 10 to 19 ms later |
| Reading the graphics driver ahead from the disk | 2 ms sooner when nothing is in memory, 0.2 ms later at every other start |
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

`sidebar.blood` works out where the rows are and what they say, `saved_tabs.blood` reads and writes the file, `git.blood` finds the branch, `naming.blood` lets the user name a tab. What tabs do is in `tabs.blood`. Decisions:

- A pinned tab without shells sleeps. It has its splits and folders, but no panes. After a start all pinned tabs sleep, so ten of them cost no shells and no memory to speak of. The tab in front is never a sleeping one, and the window closes when no tab is awake.
- The sidebar shows until the user hides it, because otherwise nobody who is new learns that there are tabs, and GNOME draws no window buttons. A file without `sidebar` counts as shown too. Nothing is saved before something changes, so somebody who never touched the sidebar has no file and sees it.
- Vein starts with a new tab in the folder it was started from, not in the pinned tab from last time. So `vein` in a folder and `vein -e` do what they always did.
- Every window is a program of its own, and all of them have the pinned tabs. A window saves only what it changed: under a lock it reads the file again and merges. It never waits for the lock, but tries again 10 ms later.
- The file is saved right after a change, so a crash loses at most the last second. Vein replaces it in one step, but doesn't wait for the disk, because that can take long.
- A damaged file is renamed to `tabs.json.damaged`, or `.damaged-2` when that exists. Vein never writes over a file that it can't read. A single tab that it can't read stays in the file, with a message at start.
- The file can be a link, and Vein writes to where it leads. A folder that Vein makes for it is readable for the user only.
- When a folder is missing or can't be entered, the shell starts in the home folder. The saved folder stays until the shell goes to another one, because a drive may only be away for now.
- The splits are saved as a list in which every split comes before its two sides. Such a list can't have a circle in it, whatever the file says.
- Vein reads the folder and the branch 0.1 seconds after a pane printed something, at most once a second. It doesn't for a tab that isn't pinned while the sidebar is hidden, unless the tab is in front and `info_bar` is on, or Vein doesn't know any folder of the pane yet. The branch comes from `.git/HEAD`, because starting `git` takes longer. When one changes, Vein reads the branch of every tab again, also of the sleeping ones, and it does so after the first frame and when the window gets the focus. A checkout in another program shows only then. A folder on a network drive that doesn't answer would hold Vein up during such a reading.
- A shell that has ended can't tell its folder any more. So Vein also reads the folder right before Enter or a key with Ctrl goes to the shell, which is when it can end. Otherwise a tab closed by `exit` would come back in the folder from before the last `cd`. That reading takes a few microseconds. With `cd folder; exit` on one line, the tab still comes back in the folder from before.
- A closed tab is remembered as a sleeping one, so opening it again is the same as waking a pinned tab. Its place counts among the pinned tabs or among the others, because a tab can be pinned meanwhile. Every way that takes a tab out of the list counts as closing it, also taking the pin out of a sleeping tab.
- A name that the user gave is kept apart from the title that programs set, so an empty name brings the title back. Pressing Enter on the title as it is makes no name of it.
- While a tab is being named, no key reaches its shell, and its panes don't have the focus. The field itself comes from `ui` (`TextField`), but Vein draws it, with a cursor that doesn't blink. A tab is found again by its `id`, because its place in the list can change meanwhile.
- Output in the first half second after leaving a tab doesn't count as new. Many programs draw once more when they lose the focus.

"Daily use" has the reasons for how tabs are dragged.

## Panels

The look of the window: the sidebar and the panes on a darker ground, with 8 points around and between the panes. `layout.blood` works out the places, `background.blood` draws the panels, `theme.blood` works out the colours of everything around them (`chrome_for`). Decisions:

- The window is cleared to the colour of the panels, and Vein draws the ground around them and the corners on top. Clearing costs the graphics card nothing.
- `ui` always clears to its own grey. `vulkan_draw.c` takes the colour of `clear_color.c` instead. On a Mac, Vein fills everything itself.
- A pane whose program set another background is filled on its own.
- The ground, the rows and the edge come from the background and the text colour of the theme. So every theme has them, and so do the user's own colours. The text on them always keeps enough contrast.
- `ui` asks the desktop for a title bar, which GNOME doesn't draw, and it can't move, resize, hide or enlarge the window. `window_frame.c` sends those requests itself. It finds the window by looking at the listeners that `ui` adds. Vein shows its own buttons only when nobody draws a title bar.
- The 8 points around the panels resize the window there. At the top only the outer 3 do, because the rest is what one moves the window by when the sidebar is hidden. Other programs have an invisible border outside of the window for this, but `ui` can't make one.
- The other sides never move the window. Otherwise a selection that starts beside the text would pull an enlarged window out of full size.
- An enlarged window has no sides to drag, and one in half of the screen only the free one.
- The shell hears of the new size when the drag pauses, so a program isn't redrawn a hundred times. That is how `ui` does it.

Not built: round corners of the window itself. Tested in GNOME's window manager without a screen (mutter 50.1, `gnome.py`), but not in the whole GNOME desktop. Not tried: X11, a Mac.

## Daily use

What daily use on Ubuntu needed. It was tested without a screen, and not yet used on a real desktop:

- **Installing.** `scripts/install.sh` copies the program to `~/.local/bin` and adds a menu entry and an icon. It puts each file there in one step, so an open window goes on and never sees half a file. The program goes last, so when something fails, the old one is still there. `ui` names the window `vein`, and the menu entry has to have the same name for the dock to put the two together.
- **Updating.** `vein update` runs the `scripts/install.sh` of the new release, because only that script knows which files that version has. It only does so for a Vein in `~/.local/bin`, or the script would leave the old one in place. The work is in the package `update` of [hemocyte/plasma](https://github.com/hemocyte/plasma), which Limulus and Pagurus use too. Nothing looks for an update by itself. `docs/site/install.sh` and `vein update` compare the SHA-256, and the signed statement is a step in the documentation, because it needs the GitHub CLI.
- **Emoji.** `emoji.c` draws each emoji once from the system's emoji font into a sheet, and `emoji.blood` swaps the emoji in a finished frame for parts of that sheet. The sheet counts as one of the pictures that `ui` allows. The font is opened with the first emoji and not at start. Most emoji in the names of tabs go the same way.
- **Emoji that `ui` draws.** Since Blood 0.0.29 `ui` has emoji in color too. It draws those in the search, in the field for a new name, and single ones such as 🐿 in the names of tabs. Panes keep Vein's own, tried with 0.0.30: `ui.terminal` shows ⚡ as a letter when the font has one, and lets an emoji of one cell cover the next letter.
- **Bold and italic.** `ui` finds a font only by its exact name. `fast_start.c` asks Fontconfig which files have the four faces and gives `ui` those names. Fontconfig also offers faces that it makes up, with an order to draw them thicker or slanted. Those are refused, because `ui` ignores the order.
- **Danish keyboard.** Letters, the signs behind AltGr and dead keys worked. One thing did not: a dead key and then a key that it can't be combined with typed nothing. `dead_keys.c` changes that, by standing in for four functions of libxkbcommon.
- **Closing.** Vein asks when the program in front of a terminal is not the shell. It checks only at that moment. The question is a line at the bottom and not a dialog, so that nothing can stand in the way of typing. `ui` doesn't say when Ctrl+Shift+Q repeats, so `window_frame.c` counts the real key presses. Under X11 and on a Mac nothing counts them, and there holding the shortcut may answer the question.
- **Ending shells.** Vein puts `/dev/null` in the place of its end of the terminal, so the system sends the hangup that every shell knows. bash and zsh then save their history, and jobs under `nohup` go on, like any other program that ignores the hangup. The shell gets two seconds, without holding the window up, and then Vein kills it. Vein asks when it wakes up, at most four times a second and at least about once, whether the shells still run, because a job in the background can keep the terminal open after `exit`.
- **Clipboard.** Programs can put text on the clipboard by printing it (OSC 52), which vim and tmux do over ssh. Only the pane in use may do that, with a message. Otherwise any file that gets printed could put a command there for the next paste. The message never takes the place of another one, or a program could push the question before closing away.
- **Full queues.** 4 MB wait for a program that doesn't read. What doesn't fit after that is dropped with a message, and the program goes on.
- **A desktop that goes away.** `ui` then asks to close only once. With a program running, Vein asked back in a window that no longer existed, and stayed behind forever. Now it closes without a question when the window can't take a new title any more.
- **Ctrl+Shift with a sign.** Since Blood 0.0.28 `ui` reports the sign that the key gives without Shift, as programs want it: Ctrl and + is = with Shift on an American keyboard, and Ctrl and / is 7 with Shift on a Danish one. `dead_keys.c` remembers what a key gave with Shift, and `with_shift` in `host.blood` compares the shortcuts with that.
- **One wheel notch.** Since Blood 0.0.28 `ui` reports a notch on Linux as 120 points, but its terminal still counts 40 points as three lines, so one notch moved nine. `wheel_step` in `pointer.blood` divides it by three.
- **Search.** It starts at the newest match, because that is nearly always the one meant. `ui` starts at the oldest, so `panes.blood` steps back once after each change of the text, and swaps Enter and Shift+Enter.
- **Dragging.** A tab moves as soon as the pointer is over another row, so there is no shadow of it to draw. A pinned tab can't be dragged out of its group, because the pin is what makes it come back. With two windows, the order of the one where a tab was dragged wins.

## Missing signs

`ui` looks for a sign that the font lacks in one other font, DejaVu Sans or else Noto Sans. `signs.c` stands in for three functions of FreeType and HarfBuzz and looks in every installed font. Decisions:

- Nothing happens until the first sign is missing in both fonts. Only then does Fontconfig sort all fonts, 0.2 ms here, and a font is opened when it has a missing sign.
- `ui` knows one number per glyph. Numbers from 65536 on mean a glyph of another font, which no real font reaches.
- Icons for private use come from a Nerd Font when one is installed, because other fonts use the same numbers for other pictures.
- A word in a script with joined letters, such as Hindi, is shaped as a whole by the font that has it.
- Hebrew and Arabic letters show, but from left to right and one per cell, because `ui` places all text that way.
- A single emoji without a partner, such as 🐿, is text by the rules of Unicode and one cell wide. Vein draws it in colour, and over two cells when the next one is empty.
- `ui` looks in the emoji font before it asks for other fonts. For a sign such as ✔, which is text in the terminal and one cell wide, `signs.c` says that the emoji font doesn't have it when another font does. Otherwise a wide picture in color would cover the next cell.

## Own shortcuts

`shortcuts.blood` reads the table `[keys]` and compares key presses with it, before the usual ones in `keys.blood`. Decisions:

- `ui` handles copy, paste and search by itself. When the user moves one of them, Vein keeps its usual keys away from `ui`.
- Shift counts only when the shortcut names it, for signs such as `/`, because where a sign needs Shift depends on the keyboard. For letters and named keys it always counts.
- F11 can't be used, because `ui` takes it for full screen before Vein sees it. On a Mac the menu of `ui` has Cmd+Q, so that always closes the window.
- A new tab is Ctrl+Shift+N, and Cmd+N on a Mac, and not T, because a tab of Vein is a row in the sidebar with panes of its own, as in cmux, and not a tab at the top of a window. Cmd+T does nothing. Ctrl+Shift+T and Cmd+Shift+T reopen a closed tab, as in browsers.
- `copy = "ctrl+c"` copies a selection once and takes it away, so the next press stops the program.
- There is no list of the current shortcuts in the window. The settings file is that list.

## Ubuntu 24.04

A Vein built on Ubuntu 26.04 also starts on 24.04, which has glibc 2.39. Blood's standard library calls `cfgetispeed` and `cfgetospeed`, and a build on 26.04 takes the versions from glibc 2.42. `terminal_speed.c` stands in for both.

On 29 December 2026 the same program ran in Docker on 24.04.5 and 26.04.1, with only packages of the standard desktop and sway without a screen. It opened, ran commands, split the pane and closed on both. The processor drew the window.

Not tried yet on 24.04: a graphics card, GNOME, X11 and building Vein there.

## Line with the engine and the branch

`engine.blood` finds the engine, `versions.blood` its version, and `view.blood` draws the line. Decisions:

- The files of the project tell the engine, because Rust and Go programs run under their own names. Only when the program in front is an engine itself does that one count. Vein looks at its file and not at its name, so `npm` is Node.
- Vein never starts the program in front to ask for its version, because one from a sandbox would then run outside it. The shell is asked in both cases. For Node and Bun it also says which file it would start. When that isn't the file that runs, as after `fnm use` or with the small starters of Volta and asdf, no version shows. `cargo`, `go` and `blood` can be started by another file than the one that then runs, so there the version of the shell shows, which is wrong after `cargo +nightly`.
- The home folder doesn't count. Otherwise a stray `package.json` there would mark every folder below it.
- The line is there without a project too. Otherwise the pane would change its size with every `cd`.
- The user's shell gives the version, with `-ic` in the project's folder, or `-lic` on a Mac, where the shells in panes are login shells too. Only its settings know which tools it has, and fnm chooses the version for each folder there. That took 0.09 seconds here, in the background, one question at a time and ten seconds at most. Vein ends an engine that hangs, also when its window closes. A small watcher does that when a crash or `kill -9` ends Vein: it reads from a pipe that only Vein holds open. The answer counts for ten minutes.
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
