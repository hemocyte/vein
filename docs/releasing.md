# Releases

1. Merge pull requests. Each becomes one commit on `main`, with the title of the pull request as its message.
2. [Birgus](https://github.com/hemocyte/birgus) keeps a pull request open with the next version, the changelog, and the version in every file that has one. `feat`, `fix` and `perf` commits and breaking changes lead to a release, and others wait for the next one.
3. Before you merge that one, run `scripts/check.py` on a computer with a graphics card. GitHub has none, and only runs the quick check.
4. Merge it when you want to release.
5. The workflow [release.yml](../.github/workflows/release.yml) makes the tag and a draft release. It builds and tests Vein on Ubuntu 26.04, adds the archive, `SHA256SUMS` and an attestation, and publishes. Then it starts the build of [the documentation](https://hemocyte.github.io/vein/), which shows the pages of the newest release.

Nothing can change in a release after it's published, and nobody can move or delete its tag.

There's only a program for Linux on x86-64. One for a Mac can come after somebody has used Vein on one. The program needs AVX2, like one that you build, because all measurements are from such a program.

The workflow needs a GitHub App, which [hemocyte/.github](https://github.com/hemocyte/.github/blob/main/docs/releasing.md) explains. Without one it does nothing.

## When a job fails

- **Before the tag exists**, fix the cause in a pull request. The next push to `main` tries again.
- **After the tag exists, and the code is fine**, open the run and choose "Re-run failed jobs".
- **After the tag exists, and the code is wrong**, delete the draft release and fix it in a pull request. The fix gets the next patch version, because the tag has to stay. Don't start the old run again after you deleted the draft, and don't start the workflow by hand either. Both make the draft again.
- **When only the job for the documentation failed**, the release is fine. The site is also built once a day.

## Where the version is

[birgus.toml](../birgus.toml) names every place, and `scripts/check-version.py` fails if they disagree. The README and the install page keep the last stable version during a prerelease. `birgus preview` shows the next version and every line that would change.

The changelog starts after commit d49c05f. The titles before that aren't conventional commits.
