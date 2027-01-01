# Third-party notices

Vein is under the [MIT license](LICENSE). These parts come from others.

A built Vein also contains parts of Blood and of what Blood is made from. The archive of a release has their
licenses in `licenses/blood`. With a Blood of your own, they're next to its compiler.

## Blood

[packages/vein_host/ui_shader.wgsl](packages/vein_host/ui_shader.wgsl) is a copy of `libs/ui/linux/shaders.wgsl.inc`
from [Blood](https://github.com/anomalyco/blood), and `ui_shader.spv` is that one compiled. The notice is here,
because `ui` has to have exactly the same text as that file.

```text
MIT License

Copyright (c) 2026 Anomaly

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Wayland protocols

These files describe protocols of Wayland, and each has its license at the top. Only the tests and the benchmark
use them.

- `tests/window/virtual-pointer.xml`, © 2019 Josef Gajdusek, is a part of
  [wlr-protocols](https://gitlab.freedesktop.org/wlroots/wlr-protocols).
- `bench/wlr-screencopy-unstable-v1.xml`, © 2018 Simon Ser and © 2019 Andri Yngvason, is from there too.
- `bench/virtual-keyboard-unstable-v1.xml`, © 2008-2011 Kristian Høgsberg, © 2010-2013 Intel Corporation,
  © 2012-2013 Collabora, Ltd. and © 2018 Purism SPC, is from
  [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots).

## Themes

The colours of all themes but `moss`, `dark` and `light` are those in
[iTerm2-Color-Schemes](https://github.com/mbadolato/iTerm2-Color-Schemes), © 2011 to present Mark Badolato, under
the same MIT license as Blood above. The themes themselves are the work of their own authors.
