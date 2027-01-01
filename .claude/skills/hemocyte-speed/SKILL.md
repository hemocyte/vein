---
name: hemocyte-speed
description: How Hemocyte projects measure speed and memory, decide which changes to keep, and write about the results. Use before benchmarking, making something faster or smaller, comparing with another program, or writing a number about speed in a page, README, changelog or pull request.
user-invocable: false
---

# Speed

## Measure

- Use the project's own script and inputs, such as `scripts/benchmark`. If it doesn't measure what you change,
  add that first.
- Build all programs the way they're released. Compare with the original's official release.
- Alternate the two programs: old, new, old, new. Do all of it twice.
- Nothing else may run at the same time. Other agents often work on the same computer, so check the load
  before and after. Wait up to 15 minutes if others use more than a few percent. Never stop a process that you
  didn't start. If it stays busy, finish the rest, publish no numbers, keep no change because of them, and say
  in your report what still has to be measured.
- Check that the output is the same. A faster program with another result is a bug.
- Also measure two copies of the same program. The difference between them is noise.
- Use typical input, and also the smallest and a very large one. Keep some aside that you don't look at while
  you work.

A gain is real when both runs show it, and it's larger than the noise. Say so if you can't measure it well.

## Make it faster

1. Find out where the time goes first, with `blood profile` or another profiler. `blood guide perf` has more.
2. Change one thing at a time, and measure each.
3. Keep a real gain if the code stays easy to follow.
4. Show the numbers and ask if the change adds unsafe code, a second version of the same logic or a rule that
   callers have to remember, or if users lose something.
5. Take out what didn't help. Write in `docs/measurements.md` what you tried and what came out, so that nobody
   tries it again.

Start time and memory count too, not only how fast large input is.

## Write about it

- Compare programs that do the same work with the same result.
- The first number is a typical case on one processor. Label numbers for more processors, and put them next to
  those for one.
- Never compare one program on many processors with another on one.
- Say where the other program is better.
- Name the version of each program, the date, the processor and the system. If ours isn't released yet, name
  the commit. Say how to measure it again.
- Give the time as well as "26 times as fast". Don't use the best case as the headline.

Measure the page `speed` again for each release, right before it, as
[these steps](https://github.com/hemocyte/.github/blob/main/docs/releasing.md#the-speed-page) say. An urgent fix
doesn't wait for that, and the page follows after the release.

One command of the project writes all numbers into the page, with the version and the date. Never mix two
versions of our program on it. If a number varies too much, find a steadier way to measure it and say so on the
page, or leave it out. Don't keep the old one.
