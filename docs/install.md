# Install on Windows

This page shows how to install LegacyShot on a real machine or in a virtual
machine.

## 1. Pick the setup file

Download a setup file from the [releases page](https://github.com/TayebYassine/LegacyShot/releases).

Each system has two setup files. They hold the same program. Use the normal
one first. The `386` one is for a 486 or an early Pentium, where the normal
setup is slow or does not start. Its program is inside the setup file.

| File                              | Use it on                          |
|-----------------------------------|------------------------------------|
| `LegacyShot-<ver>-setup-x86-32.exe` | Windows 95, 98, ME, NT 4.0, 2000, XP |
| `LegacyShot-<ver>-setup-x86-64.exe` | Windows XP x64 Edition               |
| `LegacyShot-<ver>-setup-386-x86-32.exe` | Same systems, on a 486 or an early Pentium |
| `LegacyShot-<ver>-setup-386-x86-64.exe` | XP x64, on an early CPU |

The normal setup has an uninstaller in **Add/Remove Programs**. The `386`
setup has no uninstaller: delete the folder and the shortcuts by hand.

To see which system you have, open **Start > Run**, type `winver`, and press
Enter. The window shows the Windows version.

## 2. Copy the setup file to the machine

The setup file is small. You can move it in four ways:

- Copy it to a CD or a USB stick.
- Copy it over the network.
- Copy it with a virtual CD. See [Virtual machines](vm.md).
- Use the floppy image or the CD image from `dist/`. This is the easy way for Windows 95, 98 and NT 4.0, because they cannot read a USB stick and their internet browser is too old to download the file.

The media files in `dist/` are ready to write:

| File | Write it to |
|------|-------------|
| `LegacyShot-<ver>-floppy-x86-32.ima` or `.img` | One 1.44 MB floppy disk |
| `LegacyShot-<ver>-floppy-x86-64.ima` or `.img` | One 1.44 MB floppy disk, for XP x64 |
| `LegacyShot-<ver>-cd.iso` | One CD |

Write the floppy image with a program such as [Win32DiskImager](https://sourceforge.net/projects/win32diskimager/) or [Rufus](https://rufus.ie/en/), then put the disk in the old computer. On the CD, run `SETUP.EXE` for a 32-bit Windows, or `SETUP64.EXE` for XP x64.

### Install without the setup

Every medium also holds the program itself, without the setup:

| File | Use on |
|------|--------|
| `RUN32.EXE` | Windows 95, 98, ME, NT 4.0, 2000, XP |
| `RUN64.EXE` | Windows XP x64 Edition |

To install without the setup:

1. Copy `RUN32.EXE` (or `RUN64.EXE`) to a folder on the hard disk.
2. Rename the copy to `LegacyShot.exe`.
3. Run it.

The program then works as normal. It saves its settings in `HKCU\Software\LegacyShot` and adds itself to the Run key, so it starts with Windows. It does not add Start menu shortcuts or file types. To remove it, close it, delete the folder, and delete the `HKCU\Software\LegacyShot` key.

On Windows 95 and NT 4.0, a long file name shows as a short name. For example, `LegacyShot-1.0.0-setup-x86-32.exe` can show as `LEGACY~1.EXE`. This is normal.

## 3. Run the setup file

1. Double-click the setup file.
2. Click **Yes** to install the program. The window shows the folder first.
3. Click **Yes** to start the program after the setup, or **No** to start it later.

The setup puts the program in the Program Files folder. On XP x64 this is
`C:\Program Files (x86)\LegacyShot`. It also adds:

- A tray icon. The program starts with Windows.
- A Start menu folder with the program and an uninstall link.
- An entry in **Add or Remove Programs**.
- LegacyShot in the **Open With** list for BMP, PNG, GIF, JPEG and AVI files.

After you pick LegacyShot as the default program for a picture or a video,
the file shows the picture or video icon, not the camera icon.

## 4. Check that it runs

1. Look for the camera icon near the clock. This is the tray icon.
2. If you do not see the icon, click the small arrow on the left of the clock.
3. Right-click the icon. The menu opens.

If the icon does not appear, start the program from the Start menu.

## 5. Take the first screenshot

1. Right-click the tray icon.
2. Pick **Capture full screen**.
3. The file is saved on the Desktop. The name looks like `LegacyShot_2026-12-12_15-30-00.png`.

## Remove the program

1. Open **Start > Settings > Control Panel > Add or Remove Programs**.
2. Pick **LegacyShot**.
3. Click **Remove**.

The setup removes the program, the tray icon and the file associations.
Your saved pictures and videos stay on the disk.

To remove the settings too, run `regedit` and delete the key
`HKCU\Software\LegacyShot`.

## Note for Windows NT 4.0

Windows NT 4.0 must have **Service Pack 6a**, or the program may not start.

To check, open **Start > Run**, type `winver`, and press Enter.

## Note for Windows 95

Windows 95 must be **OSR2 or later**. The first release (95a) has no USB support and some DLLs are too old. If the setup stops with a missing file error, check the Windows version.
