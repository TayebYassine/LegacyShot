# LegacyShot

LegacyShot is a free screenshot and screen recorder for old Windows versions.
It runs on Windows 95, 98, ME, NT 4.0, 2000 and XP.

The program lives in the system tray. From the tray menu, or with global
hotkeys, you can capture the screen and record AVI videos.

## Quick start

1. Download the setup file for your system.
2. Run the setup file. It installs LegacyShot and adds an icon to the tray.
3. Right-click the tray icon. Pick a capture command.
4. The file is saved to the Desktop.

## What you need

| System      | Use this setup file        |
|-------------|----------------------------|
| Windows 95  | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows 98  | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows ME  | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows NT 4.0 | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows 2000 | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows XP  | `LegacyShot-<ver>-setup-x86-32.exe` |
| Windows XP x64 | `LegacyShot-<ver>-setup-x86-64.exe` |

The 32-bit file does not run on XP x64, and the 64-bit file does not run on
32-bit Windows. Pick the right one.

## Main features

- Capture a region, a window, or the full screen.
- Save as BMP, PNG, GIF or JPEG.
- Copy the image or the file path to the clipboard.
- Record the screen to AVI with Video for Windows.
- Use an installed VfW codec, or record without compression.
- Play AVI files that hold PCM sound, with a volume slider.
- Set global hotkeys.
- Work on 8-bit (256 color) displays.

## Where to go next

- [Install on Windows](install.md) - put the program on a real machine or a VM.
- [How to use](usage.md) - the tray menu, the preferences, the viewer.
- [Build from Linux](build.md) - make the two exe files and the setups.
- [Virtual machines](vm.md) - test the program in QEMU.
- [Troubleshooting](troubleshooting.md) - when something does not work.

## Settings

All settings are in `HKCU\Software\LegacyShot` in the registry.
The program does not use INI files or `%APPDATA%`, because Windows 95 has no
`%APPDATA%`.

## License

LegacyShot is free software under the GNU General Public License version 3.
See the LICENSE file.

The copy of zlib in `src/third_party/zlib` keeps its own license.
