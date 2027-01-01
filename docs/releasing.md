# Releases

1. Merge pull requests. Each becomes one commit on `main`, with the title of the pull request as its message.
2. [Birgus](https://github.com/hemocyte/birgus) keeps a pull request open with the next version, the changelog, and the version in every file that has one. `feat`, `fix` and `perf` commits and breaking changes lead to a release, and others wait for the next one.
3. Before you merge that one, run `scripts/check` on a computer with a graphics card. GitHub has none, and only runs the quick check.
4. [Measure the speed](#the-speed-page) of the new version.
5. Merge it when you want to release.
6. The workflow [release.yml](../.github/workflows/release.yml) makes the tag and a draft release. It builds and tests Vein on Ubuntu 26.04, adds the archive, `SHA256SUMS` and an attestation, and publishes. Then it starts the build of [the documentation](https://hemocyte.github.io/vein/), which shows the pages of the newest release.

Nothing can change in a release after it's published, and nobody can move or delete its tag.

There's only a program for Linux on x86-64. One for a Mac can come after somebody has used Vein on one. The program needs AVX2, like one that you build, because all measurements are from such a program.

The workflow needs a GitHub App, which [hemocyte/.github](https://github.com/hemocyte/.github/blob/main/docs/releasing.md) explains. Without one it does nothing.

## The speed page

[The page about speed](site/speed.mdx) has the numbers of one version, so each release gets its own, right before it. The site takes this page from `main`.

1. Wait until the pull request of the release has everything, and check out its branch `birgus/release`. That has the new version already.
2. Run `scripts/benchmark --write` on a computer with a graphics card that does nothing else. It builds Vein the way it's released, measures it next to Alacritty and foot for about eight minutes, and writes the page.
3. Compare the two columns it prints at the end, which are Vein and a copy of it. If they differ by more than a few percent, run it again.
4. Read the sentences around the numbers on the page. They have no numbers, but they say which program is better at what.
5. Put the page on a branch from the newest `main`, and open a pull request such as `docs: measure 0.5.0`.
6. Merge that, run the job `Speed page` of the release again, and merge the release.

If Vein changes after that, measure it again. If a fix is urgent, release it first and measure after it. The job only reminds, and doesn't stop a release.

## When a job fails

- **Before the tag exists**, fix the cause in a pull request. The next push to `main` tries again.
- **After the tag exists, and the code is fine**, open the run and choose "Re-run failed jobs".
- **After the tag exists, and the code is wrong**, delete the draft release and fix it in a pull request. The fix gets the next patch version, because the tag has to stay. Don't start the old run again after you deleted the draft, and don't start the workflow by hand either. Both make the draft again.
- **When only the job for the documentation failed**, the release is fine. The site is also built once a day.

## Where the version is

[birgus.toml](../birgus.toml) names every place, and `scripts/check-version.py` fails if they disagree. The install page keeps the last stable version during a prerelease. `birgus preview` shows the next version and every line that would change.

The changelog starts after commit d49c05f. The titles before that aren't conventional commits.
