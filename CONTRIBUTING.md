# Contributing

Vein wants to be a small and fast terminal, so speed comes before features. [docs/decisions.md](docs/decisions.md) has what it will never have, and what was tried and left out. Read it before you start on a feature, and open an issue first, so that nobody does work that doesn't fit.

These help most:

- a program, font or desktop that Vein gets wrong, in an issue with your Ubuntu version, desktop and graphics card
- how Vein does on a Mac. Nobody has opened its window on one yet.
- a fix with a test that fails without it

## Make a change

1. Set up as the README says under [Build on Ubuntu](README.md#build-on-ubuntu) or [on a Mac](README.md#build-on-a-mac). For the window tests, also run `scripts/setup.sh` once.
2. [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) says where things are, and [AGENTS.md](AGENTS.md) has the rules and which window test belongs to which change. They count for people too.
3. Never start a test Vein by itself. It uses the pinned tabs of the one you work with. `scripts/compositor.sh` starts it in a display of its own.
4. Run `scripts/check.py --quick`, and the window tests for what you changed.
5. Open a pull request. Its title becomes the commit message, so it has to be a [conventional commit](https://www.conventionalcommits.org): `fix: ...`, `feat: ...`, `perf: ...`, `docs: ...`, `test: ...`, `refactor: ...`, `build: ...`, `ci: ...`, `chore: ...`, `style: ...` or `revert: ...`. A `!` before the colon marks a breaking change.

If you aren't a collaborator, CI waits for a maintainer to approve the run. If GitHub has no Mac free for 15 minutes, that check fails, and starts again by itself.

The [code of conduct](https://github.com/hemocyte/.github/blob/main/CODE_OF_CONDUCT.md) counts here too.
