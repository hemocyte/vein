# Security

Please report a security problem [in private on GitHub](https://github.com/hemocyte/vein/security/advisories/new), not in an issue. Include what a program has to print, or what you have to do, to see it. Fixes go into the newest version only.

Vein shows what programs print, and that may come from anyone, such as a file or another computer. These are examples of security problems:

- output that starts a program, or types something into the shell
- output that reads the clipboard, or changes it from a pane that you aren't using
- a link that runs a program, or that opens something else than its address says
- output that finds out which files you have
- output that crashes Vein, or makes it use far more memory than the limit for [pictures](docs/site/links-and-pictures.md#pictures) and the setting `scrollback` allow
