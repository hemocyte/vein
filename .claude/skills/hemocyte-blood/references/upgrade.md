# Move a project to a newer Blood

First look for the project's own steps, in `AGENTS.md`, `CONTRIBUTING.md` and `docs`. They win over these. Use
its own scripts to run Blood and the program if it has them.

1. **Keep the old program.** Build it with the old version and copy it out of `build/`, to compare with later.
2. **Install the new version** with `blood toolchain install X.Y.Z`. Don't use `blood update` or change the
   default version.
3. **Read what changed** in every version in between, not only the last one. The first command shows the
   release notes, and the second the steps to upgrade. `blood guide upgrading` explains more.

   ```sh
   gh release view vX.Y.Z -R anomalyco/blood
   gh release download vX.Y.Z -R anomalyco/blood -p UPGRADE.md -O -
   ```

4. **Change the version** in `workspace.blood`, and run `blood pkg update`. In `package.lock`, only Blood's
   own packages may change, unless Pagurus needs a newer Limulus. Commit this, because the next step needs a
   clean tree.
5. **Look at the automatic changes** with `blood rewrite --to NEW --from OLD`. Run it again with `--apply`
   when they're right.
6. **Search for the old version** in all files. Change it where it says what's needed. Leave it where it says
   what an old measurement was made with.
7. **Try each workaround again.** They're in comments that start with `Blood:`, and our open issues with the
   label `blood` have the examples. Remove a workaround when the problem is gone, the code gets simpler, the
   output stays the same and it's no slower. Then update the issue.
8. **Run the full `scripts/check`**, not only the quick part.
9. **Compare with the old program.** The output has to be the same. Measure speed and memory as
   `hemocyte-speed` says, and update the numbers in the docs.

Show the numbers and ask before you open the pull request if something is 10% slower or more, uses that much
more memory, or if the output changes. A stricter limit of the project still counts.

The title is `build: move to Blood X.Y.Z`, or `fix:`, `perf:` or `feat:` if users notice a difference. Move
one project in one pull request.
