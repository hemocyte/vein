<img src="docs/logo.svg" width="128" alt="The logo of Vein, a prompt and a cursor">

# Vein

A small, fast terminal for Ubuntu and macOS, written in [Blood](https://blood-lang.org). It answers a key press in about 2 milliseconds, keeps your tabs in a sidebar, and has splits, pictures and one settings file.

![A window of Vein, with tabs in a sidebar and three panes](docs/site/pictures/window.png)

**[The documentation](https://hemocyte.github.io/vein/)** has the [shortcuts](https://hemocyte.github.io/vein/shortcuts/), every [setting](https://hemocyte.github.io/vein/settings/), the [themes](https://hemocyte.github.io/vein/themes/), and how [fast](https://hemocyte.github.io/vein/speed/) Vein is next to Alacritty and foot.

Vein is a prototype. It runs on Ubuntu 24.04 and 26.04, with an Intel or AMD processor that has AVX2, which most have since 2013. It also [builds on a Mac](https://hemocyte.github.io/vein/build/), but nobody has opened its window on one yet.

## Install on Ubuntu

Download Vein, and check it before you use it. The last line checks that a workflow of this repository built it, and needs the [GitHub CLI](https://cli.github.com).

<!-- x-release-please-start-version -->

```sh
version=0.1.0
curl -fLO "https://github.com/hemocyte/vein/releases/download/v$version/vein-$version-linux-x64.tar.gz"
curl -fLO "https://github.com/hemocyte/vein/releases/download/v$version/SHA256SUMS"
sha256sum --check SHA256SUMS
gh attestation verify "vein-$version-linux-x64.tar.gz" --repo hemocyte/vein
```

<!-- x-release-please-end -->

Then install the libraries that it needs, which a desktop has most of, and Vein itself for you alone:

```sh
sudo apt install mesa-vulkan-drivers libvulkan1 libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 \
  libharfbuzz0b libfontconfig1 libfreetype6 fonts-dejavu-core fonts-dejavu-mono fonts-noto-color-emoji
sudo usermod -aG render "$USER"   # lets you use the graphics card without root
tar -xzf "vein-$version-linux-x64.tar.gz"
cd "vein-$version-linux-x64" && scripts/install.sh vein
```

Log out and in once. Then open Vein from the app menu, or type `vein`. [Install](https://hemocyte.github.io/vein/install/) also explains how to update and remove it.

## Contributing

[CONTRIBUTING.md](CONTRIBUTING.md) explains how to build, test and change Vein. Please report security problems [in private](SECURITY.md).

## License

Vein is under the [MIT license](LICENSE). [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) lists what comes from others.
