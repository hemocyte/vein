# Contributing

Vein wants to be a small and fast terminal, so speed comes before features. [docs/decisions.md](docs/decisions.md) has what it will never have, and what was tried and left out. Read it before you start on a feature, and open an issue first, so that nobody does work that doesn't fit.

These help most:

- a program, font or desktop that Vein gets wrong, in an issue with your Ubuntu version, desktop and graphics card
- how Vein does on a Mac. Only one person has used it on one, and not for long.
- a fix with a test that fails without it

## Make a change

1. Set up as [Build it yourself](docs/site/build.md) says. For the window tests, also run `scripts/setup` once. It unpacks sway and a few tools in `~/.cache/vein-tools` without installing them. Those tests also need `jq`, and the one in GNOME's window manager `python3-gi` and `scripts/setup --gnome`.
2. [docs/architecture.md](docs/architecture.md) says where things are, and [AGENTS.md](AGENTS.md) has the rules and which window test belongs to which change. Vein's own rules, at the top, count for people too.
3. Never start a test Vein by itself. It uses the pinned tabs of the one you work with. `scripts/compositor.sh` starts it in a display of its own.
4. Run `scripts/check --quick`, and the window tests for what you changed.
5. Open a pull request. Its title becomes the commit message, so it has to be a [conventional commit](https://www.conventionalcommits.org): `fix: ...`, `feat: ...`, `perf: ...`, `docs: ...`, `test: ...`, `refactor: ...`, `build: ...`, `ci: ...`, `chore: ...`, `style: ...` or `revert: ...`. A `!` before the colon marks a breaking change.

If you aren't a collaborator, CI waits for a maintainer to approve the run. If GitHub has no Mac free for 15 minutes, that check fails, and starts again by itself.

[AGENTS.md](AGENTS.md) and [.claude/skills](.claude/skills) have the rules for coding agents. All projects of Hemocyte share most of them, and those come from [hemocyte/.github](https://github.com/hemocyte/.github). CI fails if you change that part here.

Comments that start with `Blood:` explain where the code works around Blood. Our [issues with the label `blood`](https://github.com/hemocyte/.github/issues?q=label%3Ablood) have an example of each problem.

## Tests

`scripts/check` builds Vein and runs every test, and skips what your computer can't do. `scripts/check --quick` leaves out most window tests. GitHub runs the quick one for pull requests and for `main`, on Ubuntu without a graphics card and on a Mac. It also builds the documentation with the pages of the pull request.

## Speed

`scripts/bench.sh` compares Vein with Alacritty and foot, and `scripts/bench-check.py` compares it with the numbers in `bench/baseline.json`. `scripts/benchmark` measures everything on [the page about speed](docs/site/speed.mdx), and writes it there with `--write`. They only work on Linux:

```sh
scripts/bench.sh start 8       # start time and memory
scripts/bench.sh latency 1     # from a key press to the changed picture
scripts/bench.sh speed 3       # how fast it reads text, and the memory after it
scripts/bench.sh tabs 1 vein   # memory of ten tabs
VEIN_SIZE=800x600 scripts/bench.sh latency 1
scripts/bench.sh start 8 vein,other=PATH   # next to another Vein. A copy of the same one shows the noise
```

All three get the same font, rows, columns and history. The start is measured with one processor core kept busy, because otherwise the processor falls asleep between two starts, and about half of the windows come later. `VEIN_BUSY=0` measures it without, and `VEIN_BUSY=1` does the same for the others. Use a computer that does nothing else: any other program that keeps a core busy halves the typing delay.

`VEIN_TRACE=1` makes Vein print when its window, fonts and first frame were ready.

## Documentation

[docs/site](docs/site) has the pages of [hemocyte.github.io/vein](https://hemocyte.github.io/vein/). A change to them is on the site after the next release. To look at it before, [run the site](https://github.com/hemocyte/hemocyte.github.io#look-at-it) with your copy.

`scripts/site-pictures.sh` takes the pictures of Vein again, in a display without a screen. Run it when Vein looks different.

The rest of [docs](docs) is for people who work on Vein:

- [Architecture](docs/architecture.md): where things are
- [Decisions](docs/decisions.md): what Vein does and why
- [Measurements](docs/measurements.md): all numbers
- [Plan](docs/plan.md): what comes next
- [Releases](docs/releasing.md): how a version comes out

## Conduct

The [code of conduct](https://github.com/hemocyte/.github/blob/main/CODE_OF_CONDUCT.md) counts here too.
