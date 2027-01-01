# The pages of a project

`index` and `install` are required. If you add a page for one of the other topics here, give it this name.
Other pages are free. Don't rename or move a page as part of another change, because its address changes too.

## The menu

The groups are in this order, and a group without pages is left out:

| Group | Pages |
| --- | --- |
| Start | `install`, `use` |
| Guides | How to do one thing, such as `tabs` or `sourced-files` |
| Configuration | `settings`, `environment-variables`, `themes` |
| Reference | `options`, `formats`, `exit-status`, `shortcuts`, `library` |
| About | `speed`, `differences` |

## index

1. What it is and what it does for you, in one or two sentences.
2. One real example with its output, or a picture of the window.
3. Links to `install` and `use`.
4. A note with what doesn't work yet, or what's different for people who come from another tool.
5. What it has, if the example doesn't show that.
6. Where to report problems, the changelog and the license. A port says whose work it builds on, and that it
   isn't an official project of theirs.

## install

Which systems it runs on comes first. Then, in this order:

1. Download it.
2. Check the download. Compare the checksum, and show how to check where it was built.
3. Install it, and what has to be in `PATH`.
4. Update it.
5. Remove it, and say which files stay.
6. Build it yourself.

Birgus keeps the version in the commands up to date. Each page that has the project's version in a command or
an example needs an entry in `birgus.toml`. The version that something was measured with doesn't get one.

## use

1. The simplest command that does something.
2. How to read what it prints.
3. The usual choices, each with an example.
4. How to use it in CI, if people do that.
5. Links to the reference pages.

## options, settings, shortcuts, formats, exit-status

One sentence, then tables with one line for each thing, grouped by what people want to do. Say what the
default is and which values are allowed. `settings` starts with where the file is and an example of it. It
also says what wins when a value is set in two places, and when a change counts.

## speed

1. What is compared, with the version of each program.
2. Charts for the typical cases.
3. A table with all numbers.
4. Where the difference comes from, and where the other program is better.
5. The computer, the date, and how to measure it again.

`hemocyte-speed` has the rules for the numbers. The site takes this page from `main` and all others from the
newest release, so only link to what that release has.

## differences

For a port. What it does differently from the original on purpose, and why. Differences that aren't on purpose
are bugs.
