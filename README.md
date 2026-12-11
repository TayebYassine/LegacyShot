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

The list of installed codecs is read at run time. Only codecs that exist on the
machine are offered. Video for Windows AVI files stop at about 2 GB, so the
recorder starts a numbered file before that limit.

## Supported systems

| Build | Systems |
|---|---|
| `x86-32` | Windows 95, 98, 98 SE, ME, NT 4.0 SP6a, 2000, XP |
| `x86-64` | Windows XP x64 Edition |

The 32-bit program uses only ANSI Win32 calls and does not need `msvcrt.dll`.
It needs no feature that Windows 95 does not have. Newer features are loaded
at run time, and older systems use a fallback.

The 64-bit program only loads 64-bit VfW codecs.

## Build from Linux

The dev machine is Linux Mint 22.3 (Ubuntu 24.04 base). All output goes to
`build/` and `dist/`.

### Tools

| Tool | Used for | Status on this machine |
|---|---|---|
| Open Watcom v2 (`wcc386`, `wlink`) | 32-bit build | **missing** |
| `i686-w64-mingw32-gcc` | 32-bit fallback | ok |
| `x86_64-w64-mingw32-gcc` | 64-bit build | ok |
| `makensis` | installers | ok (3.09) |
| `qemu-system-i386`, `qemu-system-x86_64`, `qemu-img` | test VMs | ok (8.2.2) |
| `xorriso` or `genisoimage` | installer CD | ok |
| `clang-format` | `make format` | ok (18.1.3) |
| `shellcheck` | `make lint` | **missing** |
| `make`, `git`, `objdump` | build and checks | ok |
| `wine` | smoke test only | ok (9.0) |

KVM is present as `/dev/kvm`, but this user is not in the `kvm` group. The VM
script falls back to software emulation.

To get the missing tools on Ubuntu or Mint:

```
sudo apt install shellcheck
```

Open Watcom is not in apt. Download the Linux x64 binary release from
<https://github.com/open-watcom/open-watcom-v2/releases>, unpack it in
`~/opt/watcom`, and the Makefile finds it there. You can also set `WATCOM` to
another folder.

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

The build fails on a compiler warning. The 32-bit build is C89 and uses only
safe APIs. `scripts/check_imports.sh` reads the import table and fails when the
program imports a DLL or a wide-char call that Windows 95 or NT 4.0 lacks. It
also checks the PE OS and subsystem version: 4.0 for 32-bit, 5.2 for 64-bit.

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
scripts/vm.sh install --type=win98 --iso=<file in isos/>
scripts/vm.sh run --type=win98
scripts/vm.sh uninstall --type=win98
```

Types: `win95 win98 winme winnt4 win2k winxp32 winxp64`.
`vm run` attaches an installer CD made from `dist/`, so run `ship.sh` first.
See [docs/vm.md](docs/vm.md) for disk sizes, RAM limits, KVM notes and
patcher9x.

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

A counter is added when the name already exists.

## What is tested and what is not

The 64-bit program builds here and passes the import table check. The 32-bit
program is not built on this machine because Open Watcom is missing. No
Windows system was started during this work, so the tray, the captures, the
codecs, the installer and the hotkeys are not tested by hand yet.

Manual test checklist, once per Windows version:

- Tray icon appears. The menu opens. Double-click opens Preferences.
- Capture region, window and full screen. Try each image format.
- Record, pause, resume and stop. Play the AVI.
- Change a hotkey. Restart, and check the hotkey still works.
- Start with Windows on and off.
- Launch a second copy and answer Yes and No.
- Install, then uninstall. Check that the Run entry and the settings are gone.
- On Windows 95 and NT 4.0, check that the program starts and the tray icon
  survives an Explorer restart.

## Layout

```
src/core/          tray, menu, settings, capture, record, encoders
src/platform/      one interface, shared feature detection
src/ui/            preferences, window picker, about
src/util/          strings, paths, registry, clipboard, memory
src/third_party/   zlib (zlib license)
scripts/           ship.sh, vm.sh, check_imports.sh
installer/         NSIS script
docs/              short notes
```

## License

LegacyShot is free software under the GNU General Public License version 3.
See [LICENSE](LICENSE). The vendored zlib keeps its own license in
`src/third_party/zlib/LICENSE`.
