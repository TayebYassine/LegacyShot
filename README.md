# LegacyShot

LegacyShot is a free screenshot and screen recorder for Windows 95 and newer.
One 32-bit program runs on Windows 95, 98, ME, NT 4.0, 2000 and XP.
A second 64-bit build is for Windows XP x64 Edition only.

The program lives in the system tray. You can take screenshots and record AVI
videos from the tray menu or with global hotkeys.

## Features

- Capture region, window or full screen.
- Save as BMP, PNG, GIF or JPEG. Color depth and quality are adjustable.
- Copy the image or the file path to the clipboard.
- Record the screen to AVI with Video for Windows. Pause and resume work.
- Record with an installed VfW codec, or uncompressed. Split large files.
- Draw the mouse cursor into screenshots and recordings.
- Global hotkeys. Defaults are Ctrl+Shift+F1 to Ctrl+Shift+F7.
- Start with Windows. Single instance. Settings in the registry.
- Works on 8-bit (256 color) displays.

## Supported systems

| Build    | Systems                                          |
|----------|--------------------------------------------------|
| `x86-32` | Windows 95, 98, 98 SE, ME, NT 4.0 SP6a, 2000, XP |
| `x86-64` | Windows XP x64 Edition                           |

The 32-bit program uses only ANSI Win32 calls and does not need `msvcrt.dll`.
It needs no feature that Windows 95 does not have. Newer features are loaded
at run time, and older systems use a fallback.

The 64-bit program only loads 64-bit VfW codecs.

## Build from Linux

The dev machine is Linux Mint 22.3 (Ubuntu 24.04 base). All output goes to
`build/` and `dist/`.

### Tools

| Tool                                                 | Used for         |
|------------------------------------------------------|------------------|
| Open Watcom v2 (`wcc386`, `wlink`, `wrc`)            | 32-bit build     |
| `i686-w64-mingw32-gcc`                               | 32-bit fallback  |
| `x86_64-w64-mingw32-gcc`                             | 64-bit build     |
| `makensis`                                           | installers       |
| `qemu-system-i386`, `qemu-system-x86_64`, `qemu-img` | test VMs         |
| `xorriso` or `genisoimage`                           | installer CD     |
| `clang-format`                                       | `make format`    |
| `shellcheck`                                         | `make lint`      |
| `make`, `git`, `objdump`                             | build and checks |
| `wine`                                               | smoke test only  |

### Make targets

```
make            # build 32-bit and 64-bit
make x86-32     # 32-bit only (needs Open Watcom)
make x86-64     # 64-bit only
make format     # clang-format our C code
make check      # format check, shellcheck, import table check
make installer  # build installers into dist/
make clean
```

The Makefile finds Open Watcom at `~/opt/watcom` or `/opt/watcom`. For another
place, run `make WATCOM=/path/to/watcom`.

## Package

```
make all
scripts/ship.sh
```

`ship.sh` makes two ANSI NSIS installers in `dist/`:

```
LegacyShot-1.0.0-setup-x86-32.exe
LegacyShot-1.0.0-setup-x86-64.exe
```

The version comes from the `VERSION` file. The installer adds the program to
the Start Menu, can start it with Windows, and removes the Run entry and all
settings on uninstall.

## Test in a VM

`scripts/vm.sh` runs QEMU. It needs no root.

```
scripts/vm.sh list
scripts/vm.sh install --type=win98
scripts/vm.sh run --type=win98
scripts/vm.sh run --type=win98 --ship
scripts/vm.sh uninstall --type=win98
```

Types: `win95 win98 winme winnt4 win2k winxp32 winxp64`. The Windows CD must
be `isos/<type>.iso`, for example `isos/win98.iso`.

From Windows 98 to XP, setup asks for the CD again after the first reboot.
`run` therefore attaches `isos/<type>.iso` and boots from the hard disk.
Use `--ship` to attach the LegacyShot installer CD from `dist/` instead. Run
`ship.sh` before `--ship`. See [docs/vm.md](docs/vm.md) for disk sizes, RAM
limits, KVM notes and patcher9x.

## Use

1. Start `LegacyShot.exe`. It shows a tray icon and starts with Windows.
2. Right-click the tray icon to open the menu. Double-click it to open
   Preferences.
3. Pick a capture command or a record command. The hotkeys do the same.
4. Quit from the menu. A running recording is closed first.

The second launch asks if you want to replace the running copy.

Settings are stored in `HKCU\Software\LegacyShot`. The program does not use
INI files or `%APPDATA%`, because Windows 95 has no `%APPDATA%`.

Default output is the Desktop. File names use this pattern:

```
LegacyShot_YYYY-MM-DD_HH-MM-SS.png
```

## Acknowledgements & AI Assistance

Parts of this project were built with the assistance of AI. The usage of AI helped the development of this project, and I (the author) have to be honest with all users of LegacyShot.

All generated code has been manually reviewed and tested before making any commit.

## License

LegacyShot is free software under the GNU General Public License version 3.
See [LICENSE](LICENSE).

The vendored zlib keeps its own license in
`src/third_party/zlib/LICENSE`.
