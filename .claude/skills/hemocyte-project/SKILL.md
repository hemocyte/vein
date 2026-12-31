---
name: hemocyte-project
description: How Hemocyte projects are laid out, tested, ported and started. Use when researching or starting a new project, adding a feature, package or script, fixing a bug or a failing check, writing tests, comparing a port with its original, or changing CI or something that several repositories share.
user-invocable: false
---

# Projects

To start a new project, read [references/new-project.md](references/new-project.md).

## Layout

| Place | What it has |
| --- | --- |
| `packages/` | The code, one package for each job |
| `scripts/` | Commands for people, CI and agents. Shared parts are in `scripts/lib` |
| `docs/` | See the skill `hemocyte-docs` |
| `packages/*/package.blood` | What a package needs, and in `caps` what it may do. Without `caps`, it may do everything |
| `workspace.blood` | The version of Blood |
| `birgus.toml` | How releases are made, and which files have the version in them |

The program's own package only handles options, files and output. The rest is in packages that get their input
as values, so that tests don't need files or a network. Give a package only the capabilities it needs. The
layout inside a package is in `blood guide style`.

Every program has these four, under these names:

| Command | What it does |
| --- | --- |
| `scripts/setup` | Gets the tools that the checks need, without installing them on the system |
| `scripts/build` | Builds the program into `build/` |
| `scripts/check` | Runs every check that works on your computer. If that takes long, `--quick` does the most useful part |
| `scripts/package` | Packs the program for a release |

CI runs the same scripts, so that a failure there can be repeated on your computer.

## Tests

- A bug fix has a test that fails without the fix. Try that before you open the pull request.
- Never make a test weaker, skip it, or treat its input as a special case to get it to pass. If the test
  itself is wrong, fix it and say why in the pull request.
- Test what a user can see, such as output and exit status, before details inside the code.
- If a check fails for another reason than your change, say so. Don't hide it by running it until it passes.

## Ports

- The released program of the original decides, not its documentation or its source.
- Compare output, files and exit status with the original on real files. Never run or build those files.
  Commit only the list of where they come from, with checksums, because they have many licenses. Keep some
  aside that nobody looks at while working.
- Take over the tests of the original. `CONTRIBUTING.md` says how to move to a newer release of it.
- Each difference that stays needs a reason and an example in `docs/known-differences.toml`. If you can't give
  a reason, it's a bug.
- Check the license before you read or copy code. A port of a GPL program is under the GPL too. Don't copy
  code from a GPL project into one under the MIT license.

## Something that several projects need

It goes into `hemocyte/.github` first. The others use an action by the commit of its release. The maintainer
applies settings, and a script copies the rules and skills. A change to CI or releases in one project often
belongs in the others and in `template` too. Open one pull request for each repository, and link the ones that
belong together.

In workflows, give actions as a full commit with the version in a comment. Pass titles, branch names and other
outside text to shell commands in environment variables.
