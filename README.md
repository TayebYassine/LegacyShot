# LegacyShot

LegacyShot is a free screenshot and screen recorder for Windows 95, 98, ME, NT 4.0, 2000, and XP.

The program lives in the system tray. You can take screenshots and record AVI videos from the tray menu or with global hotkeys.

## Features

- Capture region, window, or full screen.
- Save as BMP, PNG, GIF or JPEG. Color depth and quality are adjustable.
- Copy the image or the file path to the clipboard.
- Record the screen to AVI with Video for Windows.
- Record with an installed VfW codec, or uncompressed.
- Global hotkeys are configurable.
- Works on 8-bit (256 color) displays.

## Supported systems

LegacyShot is built specifically for Windows, not for Linux or macOS.

| Build    | Systems                              |
|----------|--------------------------------------|
| `x86-32` | Windows 95, 98, ME, NT 4.0, 2000, XP |
| `x86-64` | Windows XP x64 Edition               |

## Build from Linux

LegacyShot is being developed on a Linux Mint 22.3 machine (Ubuntu 24.04 base). You can use [MSYS2](https://www.msys2.org/) UCRT64 for Windows, but requires more configuration.

### Tools

| Tool                                                 | Used for         |
|------------------------------------------------------|------------------|
| Open Watcom v2 (`wcc386`, `wlink`, `wrc`)            | 32-bit build     |
| `i686-w64-mingw32-gcc`                               | 32-bit fallback  |
| `x86_64-w64-mingw32-gcc`                             | 64-bit build     |
| `qemu-system-i386`, `qemu-system-x86_64`, `qemu-img` | VMs              |
| `xorriso` or `genisoimage`                           | Installer CD     |
| `clang-format`                                       | `make format`    |
| `shellcheck`                                         | `make lint`      |
| `make`, `git`, `objdump`                             | Build and checks |
| `wine`                                               | Smoke testing    |

#### Installing tools on Linux Mint 22.3:

Update the package index and install the packages available in the repositories:

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  binutils \
  git \
  mingw-w64 \
  mtools \
  qemu-system-x86 \
  qemu-utils \
  xorriso \
  clang-format \
  shellcheck \
  wine \
  wget \
  xz-utils

```

Open Watcom doesn't live in APT, so download the snapshot archive and export its environment variables:

```bash
# 1. Download and extract Open Watcom v2
sudo mkdir -p /opt/watcom
wget -O /tmp/ow-snapshot.tar.xz https://github.com/open-watcom/open-watcom-v2/releases/download/Current-build/ow-snapshot.tar.xz
sudo tar -xf /tmp/ow-snapshot.tar.xz -C /opt/watcom
rm /tmp/ow-snapshot.tar.xz

# 2. Configure environment variables
if ! grep -q 'WATCOM=/opt/watcom' ~/.bashrc; then
  cat <<'EOF' >> ~/.bashrc

export WATCOM=/opt/watcom
export PATH="$WATCOM/binl64:$WATCOM/binl:$PATH"
export EDPATH="$WATCOM/eddat"
export WIPFC="$WATCOM/wipfc"
export INCLUDE="$WATCOM/h:$WATCOM/h/nt"
EOF
fi

source ~/.bashrc
```

### Make targets

| Target           | Description                             |
|------------------|-----------------------------------------|
| `make`           | Build 32-bit and 64-bit                 |
| `make x86-32`    | Build 32-bit only, requires Open Watcom |
| `make x86-64`    | Build 64-bit only                       |
| `make format`    | Format the C code                       |
| `make setup`     | Build the setup files                   |
| `make installer` | Build the setup files and the media     |
| `make clean`     | Delete compiled build artifacts         |

## Package

```bash
make all
make setup
scripts/ship.sh
```

`make setup` makes two setup files in `dist/`: **LegacyShot-VERSION-setup-x86-32.exe** and **LegacyShot-VERSION-setup-x86-64.exe**. They are plain Win32 builds made by Watcom, so they also run on a 486. `scripts/ship.sh` makes the floppy and CD images.

## Usage

1. Start `LegacyShot.exe`. It shows a tray icon and starts with Windows.
2. Right-click the tray icon to open the menu. Double-click it to open Preferences.
3. Pick a capture command or a record command.
4. Quit from the menu. A running recording is closed first.

The record tab has its own delay field. With a capture or record delay set, a
small borderless window shows the countdown in the
middle of the screen. The screenshot or the recording starts half a second
after that window closes.

### Open files

The setup adds LegacyShot to the "Open With" list for BMP, PNG, GIF, JPEG
and AVI. Right-click a file, pick "Open With...", then LegacyShot. Pictures
open in the picture viewer, AVI files in the video player. A different file
type shows "Unsupported file format, cannot open the file."

Each file opens in its own window, so you can view many files at once.

The video player plays the sound of AVI files that hold PCM sound. The volume
slider next to the Loop box sets the level. It is greyed out when the file has
no sound.

Settings are stored in `HKCU\Software\LegacyShot`. The program does not use
INI files or `%APPDATA%`, because Windows 95 has no `%APPDATA%`.

Default output is the Desktop, and the file names use this pattern: `LegacyShot_YYYY-MM-DD_HH-MM-SS.png`

## Documentation

The docs are in `docs/` and use MkDocs with the Material theme. Each Windows
version from 95 to XP has its own VM tutorial.

```bash
python3 -m venv .venv-docs
. .venv-docs/bin/activate
pip install -r requirements-docs.txt
mkdocs serve
```

The `Docs` workflow publishes the site to GitHub Pages when a push changes a
file in `docs/`.

## Acknowledgements & AI Assistance

Parts of this project were built with the assistance of AI. The usage of AI helped the development of this project, and I (the author) have to be honest with all users of LegacyShot.

All generated code has been manually reviewed and tested before making any commit.

## License

LegacyShot is free software under the GNU General Public License version 3.
See [LICENSE](LICENSE).

The vendored zlib keeps its own license in
[`src/third_party/zlib/LICENSE`](./src/third_party/zlib/LICENSE).
