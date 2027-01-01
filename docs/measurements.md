# Measurements

"Today" is the current state. "History" has the old and new numbers, in the order they were taken, and [decisions.md](decisions.md) the decisions that came from them.

Only the numbers in one table can be compared, because the same program varies between runs. Everything here was measured on an Intel i5-9500T with UHD 630 graphics, Ubuntu 26.04, in a 1920x1080 display without a screen at 60 Hz, with Alacritty and foot from Ubuntu's packages. Names of sections in quotes are in this file or in decisions.md.

## Today, 1 January 2027

Vein from commit 940245d, shortly before version 0.4.0, built with Blood 0.0.30, next to Alacritty 0.16.1 and foot 1.25.0. Only the start is older, from that morning with Vein 0.2.1. The best number in each row is bold, and also those too close to it to tell apart:

| | Vein | Alacritty | foot |
|---|---|---|---|
| Typing delay, full screen, ms | 3.6 | 5.0 | **3.3** |
| Typing delay, 800x600, ms | 3.4 | 3.4 | **3.3** |
| Start, ms, with Vein 0.2.1 | **21.1** | 72.4 | **20.3** |
| Memory, MB | 16.6 | 59.5 | **9.7** |
| Memory right after 60 MB of text, MB | **43.2** | 119.6 | 60.9 |
| The same, seven seconds later, MB | **22.9** | 119.6 | 60.9 |
| Graphics memory, MB | 30.4 | 27.5 | **0** |
| Plain text, MB/s | **269** | 58 | 83 |
| Coloured text, MB/s | **163** | 66 | 87 |
| Unicode text, MB/s | **203** | 79 | 50 |

- foot needs less memory with an empty window. It draws without the graphics card, so it has no graphics memory.
- Alacritty needs 3 MB less graphics memory than Vein.
- Vein packs its history about five seconds after the last output. The other two keep theirs as it is.
- Ten tabs with 10,000 lines each take 54 MB in Vein one second after the last output, and 35 MB 15 seconds after it. Alacritty and foot have no tabs on Linux.
- Vein shows the sidebar until the user hides it, which 0.2.1 didn't. That makes a start about 1.3 ms slower.
- From 28 to 30 December, one core was kept busy for typing and start, so that the processor didn't fall asleep in between. This table is without that, so its typing and start are slower for all three than in the tables of those days. "Before 0.4.0" at the end has both ways, and why the start has no newer number here.

All three ran in turn in the same runs, with Liberation Mono at the same size, 60 rows and 10,000 lines of history. foot keeps only 1,000 lines unless its settings say otherwise, and then needs less memory after a lot of text. The numbers are medians: 400 key presses in two runs for each typing delay, eight windows for the memory, six rounds of text, and 40 starts. The memory of an empty window is with the sidebar. For typing and text it was hidden, so that all three had 240 or 241 columns. The start is the second of two runs that differed much: the first gave 21.1 ms for Vein, 96.5 for Alacritty and 29.6 for foot. The keys were simulated, so the delay of a keyboard and a screen is not in them.

## History

### The prototype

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

Full screen, medians, all variants in rotating order over four rounds:

| | Typing delay, ms |
|---|---|
| Vein before the fix | 8.9 |
| Without the rectangle (`pane.bg_alpha = 0`, `ui` unchanged) | 5.7 |
| Without the rectangle, and only the top 40 pixels reported as changed | 4.6 |
| Alacritty | 4.7 |

At 800x600, both changes took Vein from 4.8 to 3.5 ms, against 3.2 ms for Alacritty. Only the order within one table can be compared: runs at other times differed by up to 1.7 ms for the same program.

The test forced the smaller area from outside with a shim, because wgpu-native had no call for it. The clock of the graphics card wasn't fixed, because that needs root.

### Tabs and splits

Typing delay while the other pane prints without end, full screen at 60 Hz, medians of 60 key presses, all in rotating order:

| | Typing delay, ms |
|---|---|
| First version | 37.6 |
| Panes without the focus redrawn at most every 33 ms | 20.0 |
| And their output waits up to 3 ms while a key is being answered | 15.7 |
| Two separate foot windows, one printing | 12.0 |

The first row comes from an earlier run than the others. `ui` builds a frame and then waits until the screen can take it, so a letter typed during that wait goes out one frame later. With an idle split, or with one pane, typing is as fast as before. Start time, memory and text speed did not change beyond the noise of the measurement.

### Settings file

With a settings file, start time and typing delay are the same as before: 141 against 144 ms, and 5.7 ms for both.

### Themes

Full screen, medians of 100 key presses in rotating order:

| | Typing delay, ms |
|---|---|
| Before themes | 5.68 |
| Theme `dark`, nothing to fill | 5.75 |
| Theme `nord`, two triangles | 5.76 |
| Alacritty | 4.62 |

### Links

Typing delay full screen, medians of 100 key presses: 5.72 ms before, 5.71 ms after.

### Pictures

Typing delay full screen, medians of 100 key presses: 5.73 ms before, 5.72 ms after, 6.54 ms next to a full HD picture. Start time and memory without pictures did not change.

### Changed rows

| Medians | Before | After | Alacritty |
|---|---|---|---|
| Full screen, 400 key presses, ms | 5.64 | 4.52 | 4.64 |
| 800x600, 100 key presses, ms | 3.75 | 2.35 | 2.11 |

### Changed rows, later runs

The difference to Alacritty is smaller than the noise. In a later run of 100 key presses Vein took 4.08 ms and Alacritty 3.41 ms.

### Start time

This is from before "Fine-tuning", which took the start from 55 to 24 ms and changed wgpu-native further.

| Medians of 40 starts | Before | After | Alacritty |
|---|---|---|---|
| Start, ms | 149 | 87 | 86 |
| Memory, MB | 73 | 29 | 61 |
| Graphics memory, MB | 253 | 67 | 28 |
| Memory after 60 MB of text, MB | 94 | 43 | 121 |

What was left of the start: about 12 ms for the shaders and pipelines of `ui`, and 10 ms for opening the graphics card.

The same program varies by 20 ms between runs, so only the order within one run can be compared. The first column of the last row is from the prototype.

### Fine-tuning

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

### Sidebar and pinned tabs

The numbers are from before the panels. Medians against the version without a sidebar, measured as under "Fine-tuning":

| | Before | Hidden, no pins | Open, ten pinned tabs |
|---|---|---|---|
| Start, ms | 23.9 | 23.8 | about 4 more |
| Typing delay, full screen, ms | 2.09 | 2.09 | 2.17 |
| Memory, MB | 21 | 22 | 23 |
| Plain text, MB/s | 324 | 322 | 325 |

An idle window uses no measurable processor time in any of the three.

### Panels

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

The first version cleared the window to `ui`'s grey and filled the ground and the panels. A frame that redraws the whole window took 1 ms longer then.

Resizing changed neither the start nor the typing delay.

### Daily use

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

### Missing signs and own shortcuts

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

### Line with the engine and moving sidebar

Medians before and after both, two copies of each in alternating order:

| | Before | After |
|---|---|---|
| Start, ms | 23.5, 23.3 | 23.5, 23.5 |
| Typing delay, full screen, ms | 2.09, 2.11 | 2.09, 2.15 |
| Plain text, MB/s | 313, 305 | 321, 312 |
| Coloured text alone, ten rounds, MB/s | 168, 171 | 168, 171 |
| Unicode text, MB/s | 187, 193 | 194, 189 |
| Memory, MB | 22.2, 22.3 | 22.7, 22.6 |

### After the review, 29 December 2026

Medians, before and after the changes that came from a review of the whole code. The copies took turns:

| | Before | After |
|---|---|---|
| Start, ms | 23.1 | 23.2 |
| Typing delay, full screen, ms | 2.14 | 2.13 |
| Plain text, MB/s | 321 | 312 |
| Coloured text, MB/s | 185 | 181 |
| Unicode text, MB/s | 190 | 190 |
| Memory, MB | 22.7 | 22.7 |

An idle window uses no measurable processor time, before and after.

### Without wgpu-native, 29 December 2026

Vein's own layer on Vulkan (`vulkan_*.c`) against wgpu-native with twelve patches. Two runs each, all three programs in turn, with the same font:

| | Before | After | Alacritty |
|---|---|---|---|
| Start, ms | 23.3, 23.5 | 21.6, 21.7 | 65.4, 65.9 |
| Typing delay, full screen, ms | 2.18, 2.15 | 2.11, 2.06 | 2.64, 2.66 |
| Typing delay, 800x600, ms | 2.09, 2.09 | 2.07, 1.96 | 1.95, 2.02 |
| Memory, MB | 21.2, 21.2 | 15.1, 15.1 | 43.7, 43.5 |
| Graphics memory, MB | 31.9, 31.9 | 30.4, 30.4 | 27.5, 27.5 |
| Memory after 60 MB of text, MB | 37.3, 37.4 | 31.4, 31.3 | 103.5, 103.6 |
| Plain text, MB/s | 309, 308 | 309, 318 | 59, 59 |
| Coloured text, MB/s | 180, 189 | 187, 182 | 65, 65 |
| Unicode text, MB/s | 194, 193 | 194, 196 | 79, 80 |
| Ten tabs with 10,000 lines each, MB | 200, 200 | 194, 194 | |
| Graphics memory with ten tabs, MB | 33.4, 33.4 | 30.9, 30.9 | |
| Processor time per key, ms | 1.04, 1.05 | 1.03, 1.04 | |
| Size of the program, MB | 8.4 | 4.5 | |
| Clean build, seconds | 135 | 59 | |

- 71 of the 135 seconds were for wgpu-native.
- The processor time per key stays the same, so it was not in wgpu-native. It is in Vein, `ui` or the driver.
- `ANV_DEBUG=no-slab` still helps. Without it: 46.3 MB of graphics memory instead of 30.4, and a start of 23.0 ms instead of 21.7.
- Making the first images of the window on another thread, as one of the patches did, is not worth it any more. It takes 0.7 ms. The first card is there after 5.6 ms, the last pipeline after 7.8 ms and the first picture after 18.5 ms.

Pictures of the same 18 very full screens are the same to the last pixel, under Wayland, under X11 (Xwayland) and drawn by the processor. So are 27 others at 100%, 150% and 200%, with splits, the sidebar, a picture, emoji, the search, a light theme, a message, and after another window size.

### Long histories, 29 December 2026

What 10,000 lines cost in `vt`, in kB, and how long one page of 256 kB takes. A line takes room for the whole width of the window:

| Text, columns | Unpacked | Packed | Packing a page, µs | Worst page, µs |
|---|---|---|---|---|
| 12 colours a line, 213 | 17,700 | 230 | 210 | 590 |
| `git log -p`, 213 | 18,200 | 460 | 390 | 1,150 |
| `git log -p`, 80 | 7,800 | 370 | 690 | 1,500 |
| List of files, 213 | 17,700 | 700 | 540 | 950 |

`vt` never packs the page with the screen and one or two around it, so a packed pane still has about 0.75 MB. Memory of the window in MB, before and after `packing.blood`:

| | Before | After |
|---|---|---|
| Ten tabs with 10,000 lines each, one second after the last output | 196 | 56 |
| The same, 15 seconds later | 35 | 35 |
| Three hidden tabs that print 1,500 lines a second | 73 | 32 |
| Typing delay in front of those three, ms | 2.12 | 2.11 |

Vein leaves the pane on screen to `ui`, which packs it after three quiet seconds. Packing it also while it goes on printing was tried, with 10,000 lines in it. That took 23 MB instead of 42, but a search letter then took 25 ms instead of 14, and a new font size 22 ms instead of 10.

### Quiet windows, keys and scrolling, 29 December 2026

Processor time in ms, medians. "Before" already draws without wgpu-native and packs hidden tabs. The last two rows are ms per second, measured once:

| | Before | After |
|---|---|---|
| One key | 1.05 | 0.89 |
| One scroll step | 1.44 | 1.14 |
| Going to another tab | 1.08 | 0.91 |
| A split | 8.5 | 6.8 |
| Another font size | 9.4 | 8.6 |
| An empty prompt | 1.60 | 0.06 |
| A prompt with 10,000 lines behind it | 2.40 | 0.06 |

- `ui` drew a frame for every blink of the cursor, also when the cursor doesn't blink. That was nearly all of the time in the last two rows. The sections above call an idle window free, but this closer look found that it wasn't.
- `ui` asks the driver about a frame that it has just sent, which takes 0.18 ms. Vein now leaves that question out.
- Without those frames, the memory of a sent picture stayed until the next key. With a picture of 1600x900 on the screen that was 42.4 MB of graphics memory instead of 36.6. Vein now frees it while nothing is drawn, so it is 36.6 MB again.
- Typing above a pane that prints without end: 13.0 to 12.1 ms at 60 Hz and 3.9 to 2.7 ms at 144 Hz, 300 keys, from reading that pane for a shorter time. "Whole histories, and typing next to a flood" has what came after that.
- The start, the typing delay with one pane, memory and text speed stayed the same.
- At 3840x2160 a key takes 2.1 ms to the screen, in Alacritty 5.5. At 144 Hz it is 1.7 and 2.5 ms.
- Of 4,500 keys, 7 took longer than 9 ms. In most of them a thread waited for a processor core, or the measuring tool wrote to the disk.

### Starting sooner, 29 December 2026

The first column is the main branch, the second the branch before these changes. Medians, all programs in turn, with a font in the settings, on an Intel card:

| | Main | Before | After |
|---|---|---|---|
| Start, ms | 25.9 | 23.9 | 16.4 |
| Launch until the shell runs, ms | 19.3 | 18.3 | 2.9 |
| Prompt of plain bash on screen, ms | 35.3 | 33.0 | 15.3 |
| Prompt of zsh without settings, ms | 52.6 | 51.2 | 36.7 |
| Prompt of zsh with oh-my-zsh and fnm, ms | 115.9 | 113.8 | 100.1 |
| Start without compiled shaders, ms | 148 | 140 | 92 |
| Start with Vein and its libraries not in memory, ms | 85 | 80 | 70 |
| Memory, MB | 23.1 | 17.1 | 17.0 |
| Graphics memory, MB | 31.9 | 30.4 | 30.4 |
| Typing delay, full screen, ms | 2.09 | 2.02, 2.03 | 2.08, 2.07 |
| Typing delay, 800x600, ms | 2.03 | 2.10 | 2.06 |

- A new tab takes 1.6 ms to its shell and 2.6 ms to its picture, a split 1.8 and 2.9 ms, and waking a pinned tab 1.7 and 2.5 ms. Starting an empty program takes 0.6 ms.
- What is left of a start: 2.0 ms until Vein's first line, of which its libraries take 1.3 ms. Then 6.5 ms for the Vulkan driver, 5.4 ms at the same time for Fontconfig, and 5 ms for the images of the window and the first frame.

Tried, and not worth it:

- Loading the Vulkan driver on a thread of its own: 15.8 ms both ways. The Vulkan loader and Vein then wait for each other.
- Showing the Vulkan loader only the file of the right driver: less than 0.1 ms.
- Making the surface of the window before the device, with the fonts on two threads: 15.6 ms both ways. The main thread waits for Fontconfig then.
- Reading the driver ahead from the disk: 58.2 ms before and 56.2 ms after when nothing is in memory, but 16.9 and 17.1 ms when it is.

### Real programs, 29 December 2026

Programs were recorded once in a window of 241 or 213 columns and then played back at their own pace, with the font and colours of the settings. The recordings of an agent, a progress bar, small output and a spinner are made up. The agent marks its pictures with mode 2026. Before and after the changes, with Alacritty next to it, on an Intel card at 60 Hz. Processor and graphics time are in ms for the whole recording of 3 or 4 seconds:

| | Processor | Graphics | Frames |
|---|---|---|---|
| vim | 53 → 46, Alacritty 62 | 90 → 66, 98 | 69 → 55, 69 |
| `less` | 27 → 27, 41 | 52 → 38, 64 | 36 → 26, 37 |
| htop | 48 → 49, 97 | 33 → 34, 293 | 66 → 66, 92 |
| tmux with two panes | 85 → 88, 125 | 201 → 203, 295 | 159 → 160, 160 |
| Shell, `ls` and `git` | 21 → 22, 36 | 36 → 35, 65 | 29 → 28, 40 |
| Progress bar | 74 → 77, 109 | 37 → 37, 188 | 188 → 187, 189 |
| 50 bytes, 100 times a second | 68 → 69, 106 | 34 → 34, 172 | 188 → 188, 189 |
| Agent, 30 pictures a second | 42 → 43, 53 | 25 → 25, 100 | 91 → 91, 91 |
| Agent, 120 pictures a second | 101 → 101, 132 | 50 → 50, 238 | 188 → 188, 189 |

And without the pauses:

| | Before | After | Alacritty |
|---|---|---|---|
| Build log in 226,000 pieces, processor ms | 385 | 66 | 513 |
| The same, times Vein woke up | 49,000 | 900 | 48,000 |
| The same, ms until all is read | 525 | 482 | 556 |
| Agent at 120 pictures a second, longest time between two frames, ms | 123 | 17 | 17 |
| The same, ms until all is read | 185 | 190 | |
| Agent at 60 pictures a second, ms until all is read | 66 | 72 | |
| `less`, from the last byte of a page to the frame with all of it, ms | 8.5 | 0.9 | 0.8 |
| vim, the same for its pictures, mean, ms | 5.2 to 7.1 | 3.9 to 4.5 | 5.4 |
| Typing delay in vim, letters and commands, ms | 2.94, 3.00 | 2.95, 2.95 | |
| Typing delay in front of a hidden tab that prints words, ms | 2.28 | 2.21 | |
| Typing delay next to a pane that prints words, ms | 6.76 | 6.81 | |

- One small chunk costs about 0.36 ms from reading to the picture. About 45% of that is the graphics driver, 36% the layout in `ui`, 1% reading, and 2% Vein's own work on the frame.
- In a flood `vt` takes about 80% of the main thread. For `git log -p` that is 46% in its main loop, 14% in colours and cursor movement and 12% in scrolling. In programs with pauses it is 2.5 to 4%.
- Three things got slower. An agent that never pauses is read 3 to 8% slower, because its pictures are now drawn. The key that vim shows in the corner while it works, such as `^F`, comes about 4 ms later. And a program that prints 1000 words without a pause and then asks something waits up to 1 ms longer for one in twenty answers.
- sway works about twice as long on a frame of Vein as on one of Alacritty. Both send one picture a frame, but the Vulkan driver adds sync points and a frame callback of its own. Whether that is the cause was not tested.

Tried, and left out:

- Drawing at once instead of 8 ms later when a second picture follows a pause: htop shows its picture after 0.6 ms instead of 7.7. But a shell command then takes 69 frames instead of 60 and 15% more processor time.
- 30 frames a second for steady output: 40% less processor time for the agent at 60 pictures a second and for small output, 27% less for tmux. But text comes 17 ms later on average.
- Leaving out frames where nothing changed: only vim has them, 13 of 71. It saves 6% of the graphics time and nothing of Vein's processor time.

### Whole histories, and typing next to a flood, 29 December 2026

The first tab now keeps all lines from the settings. 12,000 numbered lines in a full-screen window: before, the oldest one left was 7,425, now it is 1,350. The other pane in the second table prints without end, with 180 keys typed above it:

| | Before | After |
|---|---|---|
| Memory one second after a lot of text, MB | 14.6 | 26.4 |
| The same, six seconds after, MB | 6.4 | 6.6 |
| Plain text, two runs, MB/s | 320, 322 | 294, 286 |
| Coloured text, two runs, MB/s | 192, 187 | 182, 197 |
| Unicode text, two runs, MB/s | 194, 195 | 190, 190 |

| | Before | After |
|---|---|---|
| Typing delay, median, ms | 9.5 | 2.7 |
| Nine of ten keys are faster than, ms | 24.7 | 5.7 |
| Frames a second meanwhile | 35 | 19 |

Typing without such a pane is the same, 2.07 and 2.04 ms.

More lines also take longer to go through. In the first tab, with 10,000 coloured lines printed in a full-screen window, processor time in ms, medians of two rounds:

| | Before | After |
|---|---|---|
| A letter in the search | 6.2 | 9.3 |
| A split | 7.1 | 10.1 |
| Closing a split | 8.4 | 15.6 |
| Another font size | 8.7 | 11.3 |

A key, a scroll step, going to another tab and ten tabs together (50 MB) stay the same.

### The whole day, 29 December 2026

Medians on an Intel i5-9500T with UHD 630 graphics, 29 December 2026, all with the same font in the settings. "Morning" is Vein before the work of that day:

| | Vein | Morning | Alacritty |
|---|---|---|---|
| Start, ms | 16.5 | 25.6 | 67.1 |
| Typing delay, full screen, ms | 2.03 | 2.08 | 2.63 |
| Memory, MB | 17.1 | 23.0 | 59.1 |
| Memory after 60 MB of text, MB | 43.6 | 37.7 | 111.7 |
| Ten tabs with 10,000 lines each, MB | 51 | 198 | |
| Graphics memory, MB | 30.4 | 31.9 | 27.5 |
| Processor time per key, ms | 0.88 | 1.08 | |
| Plain text, MB/s | 290 | 311 | 59 |
| Coloured text, MB/s | 189 | 181 | 64 |
| Unicode text, MB/s | 190 | 193 | 80 |

Vein keeps 10,000 lines in this test. In the morning it kept only 4,500 of them. That took 12 MB less and made plain text 10% faster. About five seconds after the last output the history is packed, and the difference in memory is gone. Searching and splitting in a full first tab take longer too, because there are twice as many lines.

### Blood 0.0.28, 30 December 2026

Vein with Blood 0.0.25 and 0.0.28 in turns, with `scripts/bench-check.py --vs`, two runs:

| | 0.0.25 | 0.0.28 |
|---|---|---|
| Start, ms | 16.7, 16.6 | 16.5, 16.8 |
| Typing delay, full screen, ms | 1.84, 1.87 | 1.86, 1.85 |
| Memory, MB | 16.4, 16.3 | 16.5, 16.5 |
| Graphics memory, MB | 30.4, 30.4 | 30.4, 30.4 |
| Memory after 60 MB of text, MB | 42.4, 42.4 | 42.5, 42.6 |
| Plain text, MB/s | 310, 228 | 298, 219 |
| Coloured text, MB/s | 185, 194 | 161, 150 |
| Unicode text, MB/s | 181, 188 | 175, 176 |
| Program, MB | 4.43 | 4.58 |

Another program used the computer now and then, so the speeds of text vary. Processor time varies less. Vein needs 8.1 ms for 1 MB of coloured text, and 7.4 before. That is 10% more, and plain text costs the same (the best of 18 rounds each).

The cause is `vt`, the terminal in Blood. A small program that only feeds it, built with the same Blood, needs 5.5 ms for 1 MB of coloured text with `vt` from 0.0.28 and 4.4 with the one from 0.0.25, 23% more. About half of that comes from two changes: `StyleTable.try_intern` now converts all three colours of a style each time, and the states for escape codes became one. Vein can't replace `vt`, because Blood refuses a local copy next to `ui.terminal`.

### Blood 0.0.30, 1 January 2027

Vein with Blood 0.0.28 and 0.0.30 in turns, with `scripts/bench-check.py --vs`, two runs on a quiet computer:

| | 0.0.28 | 0.0.30 |
|---|---|---|
| Start, ms | 20.8, 20.4 | 20.4, 20.8 |
| Typing delay, full screen, ms | 3.55, 3.53 | 3.55, 3.50 |
| Memory, MB | 16.0, 16.0 | 16.0, 16.0 |
| Graphics memory, MB | 30.4, 30.4 | 30.4, 30.4 |
| Memory after 60 MB of text, MB | 42.0, 42.0 | 42.0, 42.1 |
| Plain text, MB/s, eight rounds | 263 | 274 |
| Coloured text, MB/s, eight rounds | 167 | 164 |
| Unicode text, MB/s, eight rounds | 186 | 207 |
| Program, MB | 4.58 | 4.27 |

Unicode text is 11% faster in every run. Coloured text is as slow as with 0.0.28, because `vt` didn't change. Plain text varies too much to tell apart: two copies of the same program gave between 197 and 287 MB/s.

Since 0.0.29 `ui` draws exactly the pixels of the screen at scales such as 125%. Before, it drew at twice the size, and the desktop made the picture smaller:

| | 0.0.28 | 0.0.30 |
|---|---|---|
| Graphics memory at 125%, MB | 69.1 | 30.4 |
| Graphics memory at 150%, MB | 49.6 | 30.4 |
| Typing delay at 125%, ms | 3.4 | 3.5 |
| Typing delay at 150%, ms | 4.5 | 4.5 |

With an emoji that `ui` draws itself, such as 🐿 in the name of a tab, Vein needs 34.6 MB of graphics memory instead of 30.4, because `ui` then makes a second texture. Emoji in a pane cost the same as before, and so does a start: `fast_start.c` looks up the emoji font on its own thread.

A window of `ui` with the real wgpu-native opens in 110 to 125 ms with 0.0.30, in 109 to 137 with 0.0.28, and Vein in 21 to 24 in the same runs. So Vein's own files still pay off.

### Waiting and hidden tabs, 1 January 2027

Two things kept Vein busy while nothing on the screen changed. Before is Vein 0.3.0, and both were measured with one window of 100 by 30 characters:

| | Before | After |
|---|---|---|
| A large paste into a program that reads nothing, such as `sleep`: wakeups per second | 843 | 20 |
| The same, processor time | 7% of a core | 0% |
| An open search in a hidden tab with 10,000 lines that prints 20 lines a second, processor time | 7% of a core | 0% |

Nothing else got faster or slower. All changes of that day together against 0.3.0, with `scripts/bench-check.py --vs`, two runs on a quiet computer:

| | Before | After |
|---|---|---|
| Start, ms | 21.2, 21.4 | 21.1, 20.4 |
| Typing delay, full screen, ms | 3.52, 3.55 | 3.55, 3.53 |
| Memory, MB | 16.3, 16.2 | 16.1, 16.3 |
| Graphics memory, MB | 30.4, 30.4 | 30.4, 30.4 |
| Memory after 60 MB of text, MB | 42.5, 42.7 | 42.7, 42.5 |
| Plain text, MB/s | 277, 275 | 268, 270 |
| Coloured text, MB/s | 159, 168 | 168, 165 |
| Unicode text, MB/s | 208, 209 | 207, 209 |
| Program, MB | 4.57 | 4.58 |

A profile shows where the rest goes:

- **Start:** the Vulkan driver, and Fontconfig on its own thread.
- **Typing:** the Vulkan driver, `ui` and Wayland.
- **Text:** `vt`, and the kernel when it hands the text over.
- **Memory:** 4.4 of 16 MB are Intel's Vulkan driver, and 4.1 are the code of Vein.

Looked at, and not changed:

- **Signs that aren't ASCII** make a frame slower. Processor time per frame with one changed letter, 100 by 28 characters: 1.2 ms with ASCII, 4 with Chinese or arrows, and 8 with lines as in boxes. Three quarters of it is `ui.terminal`, which works out every row again and draws each cell of a line on its own. Blood: hemocyte/.github#45 and hemocyte/.github#47.
- **A search that is open on the screen** while a program prints takes 25% of a core, and 2% without the search. `ui` searches the whole history again after every output. Blood: hemocyte/.github#46.
- **Reading the pinned tabs** after the shell has started, and not before, saves less than 0.3 ms.
- **Keeping the processor busy** for 10 ms before each start doesn't make the times of Vein steadier. Keeping one core busy the whole time does.
- **The check of the start can fail by chance.** In one of three runs 0.3.0 came out 29% slower than a copy of itself. So measure again before you believe it.

### The sidebar at the first start, 1 January 2027

Vein 0.3.1 against a Vein that shows the sidebar when there is no `tabs.json`. Both started without that file, in turns, 70 times each, in two runs at 240 Hz and one at 60 Hz. Quarter and median in milliseconds:

| Run | 0.3.1, no sidebar | With the sidebar |
|---|---|---|
| 60 Hz | 21.4, 29.3 | 22.2, 30.2 |
| 240 Hz | 21.9, 29.7 | 22.2, 30.4 |
| 240 Hz | 21.3, 29.5 | 22.3, 30.4 |

So the sidebar costs something at start, the same as in 0.3.1 when it was left open. It looks like 0.3 to 1 ms here, but the better measurement in "Before 0.4.0" below says 1.3. Typing takes 3.5 ms with and without it, and the memory goes from 16.3 to 16.5 MB. `scripts/bench.sh` starts without a `tabs.json`, so from now on its Vein has the sidebar.

### Before 0.4.0, 1 January 2027

Vein from commit 940245d and 0.3.1, each with a copy of itself, so that the difference between two copies shows the noise. All programs took turns in a new order each round, with a random pause of up to one frame before each start.

**Start.** At 60 Hz and without a busy core, the median can't be used. The starts of each program form two groups of about the same size, and the median lands in one or the other. With 60 starts a run, two copies of foot gave 20 and 28 ms, and one of them 48 in one run and 20 in the other. The later group comes 7 ms later with Vein, 28 with foot and 30 with Alacritty. It isn't the frame of the screen, because at 240 Hz Vein has the same two groups. With one core kept busy, as under "Fine-tuning", the later group is gone. Without that, only the first quarter is steady:

| Quarter of the starts, ms | Run 1 | Run 2 | 240 Hz |
|---|---|---|---|
| 940245d, sidebar | 21.9, copy 22.2 | 22.0, copy 22.1 | 22.2, copy 22.1 |
| 940245d, hidden sidebar | 20.6 | 20.8 | 20.9 |
| 0.3.1 | 20.8, copy 20.7 | 20.7, copy 20.7 | 20.9 |
| 0.3.1, sidebar left open | 21.9 | 22.2 | 22.0 |
| Alacritty | 72.0, copy 71.9 | 71.9, copy 72.1 | |
| foot | 20.2, copy 20.1 | 19.9, copy 20.0 | |

In the run from which "Today" has the start, the quarters were 20.5 ms for Vein, 71.8 for Alacritty and 19.9 for foot.

So the sidebar costs 1.1 to 1.5 ms at start, also with a busy core, and the rest of Vein starts as fast as 0.3.1. The processor agrees: a start takes 212.0 million instructions with the sidebar and 205.4 without, in both versions, and two copies differ by less than 0.1. A program straight from the linker starts as fast as a copy of it.

**With one core kept busy**, medians of 50 starts and 200 key presses, with a hidden sidebar for typing:

| | 940245d | 0.3.1 | Alacritty | foot |
|---|---|---|---|---|
| Start, ms | 18.0, copy 18.1 | 16.6 | 67.7 | 16.0, copy 15.9 |
| Start, hidden sidebar, ms | 16.8 | 16.6 | | |
| Typing delay, full screen, ms | 1.72 | 1.74 | 2.64 | 2.06 |
| Typing delay, 800x600, ms | 1.65, copy 1.65 | 1.61 | 1.83 | 2.06 |

Apart from the sidebar, that is at least as fast as on 30 December. So typing and start look slower in the tables of 1 January because of how they were measured.

**The rest**, with a hidden sidebar in both and no busy core:

| | 0.3.1 | 940245d | Its copy |
|---|---|---|---|
| Typing delay, full screen, ms | 3.53 | 3.56 | 3.56 |
| Typing delay, 800x600, ms | 3.41 | 3.41 | 3.41 |
| Memory, MB | 16.4 | 16.4 | 16.5 |
| Graphics memory, MB | 30.4 | 30.4 | 30.4 |
| Memory after 60 MB of text, MB | 43.2 | 43.2 | 43.2 |
| The same, seven seconds later, MB | 23.0 | 22.9 | 23.0 |
| Ten tabs with 10,000 lines each, MB | 53.7, 53.9 | 53.4 | 53.9 |
| Plain text, MB/s | 263 | 269 | 278 |
| Coloured text, MB/s | 164 | 163 | 161 |
| Unicode text, MB/s | 204 | 203 | 203 |

With the sidebar the memory is 16.6 MB, and typing takes as long as without it. Without a `tabs.json`, 0.3.1 hides it and takes 16.3 MB.
