---
title: The info bar
description: What the line below each pane says about your project, and where Vein gets the version from.
---

The line at the bottom of a pane shows the Git branch on the left, and on the right the engine of the project you are in, with its version. It only shows when there is a branch or an engine. A low pane doesn't have the line, and `info_bar = false` in the [settings](settings.md) turns it off.

Without a branch and an engine, the room for the line stays empty, so that the pane keeps its size when you go to another folder.

## Engines

Vein looks for these files, from the folder of the pane up to the top of the repository. Your home folder itself doesn't count.

| Engine | Files |
| --- | --- |
| Blood | `package.blood`, `workspace.blood` |
| Bun | `bun.lock`, `bun.lockb`, `bunfig.toml` |
| Go | `go.mod` |
| Node | `package.json` |
| Rust | `Cargo.toml` |

While a program such as `npm` or `cargo` runs, the line shows its engine instead.

## Versions

The version is the one that a new pane in that folder would get. Vein asks your shell for it in the background, so it follows tools such as fnm, nvm and rustup. It asks again after ten minutes.

- After `fnm use` in a pane, the line keeps the old version, and shows none while Node runs there. Vein never starts the running program itself to ask.
- When a file such as `rust-toolchain.toml` names a path instead of a version, Vein doesn't ask, because that would start a program of the project's choice.
