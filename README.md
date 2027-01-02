<img src="docs/logo.svg" width="128" alt="The logo of Vein, a prompt and a cursor">

# Vein

A small, fast terminal for Ubuntu and macOS, written in [Blood](https://blood-lang.org). It answers a key press in about 3.5 milliseconds, keeps your tabs in a sidebar, and has splits, pictures and one settings file.

![A window of Vein, with tabs in a sidebar and three panes](docs/site/pictures/window.png)

**[The documentation](https://hemocyte.github.io/vein/)** has the [shortcuts](https://hemocyte.github.io/vein/shortcuts/), every [setting](https://hemocyte.github.io/vein/settings/), the [themes](https://hemocyte.github.io/vein/themes/), and how [fast](https://hemocyte.github.io/vein/speed/) Vein is next to Alacritty and foot.

Vein is a prototype. It runs on Ubuntu 24.04 and 26.04, with an Intel or AMD processor that has AVX2, which most have since 2013. It also runs on a Mac with Apple silicon when you [build it yourself](https://hemocyte.github.io/vein/build/), but only one person has tried that, and not for long.

## Install on Ubuntu

```sh
curl -fsSL https://hemocyte.github.io/vein/install.sh | sh
```

This downloads the newest version, compares its SHA-256, and installs it for you alone. It never uses `sudo`, and prints the commands for what only root can change. Then open Vein from the app menu, or type `vein`. Later, `vein update` gets a newer one.

[Install](https://hemocyte.github.io/vein/install/) explains what Vein needs, how to check where a download was built, and how to remove it.

## Contributing

[CONTRIBUTING.md](CONTRIBUTING.md) explains how to build, test and change Vein. Please report security problems [in private](SECURITY.md).

## License

Vein is under the [MIT license](LICENSE). [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) lists what comes from others.
