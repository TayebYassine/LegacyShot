# LegacyShot

LegacyShot is a free screenshot and screen recorder for Windows 95, 98, ME, NT 4.0, 2000, and XP.

The program lives in the system tray. You can take screenshots and record AVI videos from the tray menu or with global hotkeys.

<img src="./assets/screenshot-winxp32.png" />

## Features

- Capture region, window, or full screen.
- Save as BMP, PNG, GIF or JPEG. Color depth and quality are adjustable.
- Copy the image or the file path to the clipboard.
- Record the screen to AVI with Video for Windows.
- Record with an installed VfW codec, or uncompressed.
- Open a picture or a video in its own window. The picture viewer zooms and
  scrolls.
- Global hotkeys are configurable.
- Works on 8-bit (256 color) displays.
- Explorer shows a picture icon for pictures and a video icon for AVI files
  when LegacyShot opens them.

## Supported systems

| Build    | Systems                              |
|----------|--------------------------------------|
| `x86-32` | Windows 95, 98, ME, NT 4.0, 2000, XP |
| `x86-64` | Windows XP x64 Edition               |

## Install

Download a setup file from the [releases page](https://github.com/TayebYassine/LegacyShot/releases).
The `x86-32` setup runs on every Windows version from 95 to XP.
The `x86-64` setup is for XP x64.
On a 486 or an early Pentium, use the `setup-386` file instead.

See [Install on Windows](docs/install.md) for the full steps and for the
floppy and CD images.

## Usage

1. Start `LegacyShot.exe`. The first start asks for a quality profile, then
   the program shows a tray icon and starts with Windows.
2. Right-click the tray icon to open the menu. Double-click it to open Preferences.
3. Pick a capture command or start a recording.
4. Quit from the menu. A running recording is closed first.

See [How to use](docs/usage.md) for the Preferences window and the viewers.

## Build from Linux

You need Open Watcom v2, MinGW-w64 and some small tools. The
[build page](docs/build.md) lists them and shows how to install them.

```bash
make all        # the 32-bit and the 64-bit exe
make setup      # the four setup files
scripts/ship.sh # the floppy and CD images
```

Run `make check` before you send a change.

## Documentation

The docs are in `docs/` and use MkDocs with the Material theme.

```bash
python3 -m venv .venv-docs
. .venv-docs/bin/activate
pip install -r requirements-docs.txt
mkdocs serve
```

The `Docs` workflow publishes the site to GitHub Pages when a push changes a file in `docs/`.

## Acknowledgements & AI Assistance

Parts of this project were built with the assistance of AI. The usage of AI helped the development of this project, and I (the author) have to be honest with all users of LegacyShot.

All generated code has been manually reviewed and tested before making any commit.

## License

LegacyShot is free software under the GNU General Public License version 3.
See [LICENSE](LICENSE).

The vendored zlib keeps its own license in
[`src/third_party/zlib/LICENSE`](./src/third_party/zlib/LICENSE).

#### Not an official product from Microsoft, nor approved by Microsoft.
