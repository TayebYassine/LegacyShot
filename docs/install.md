# Install on Windows

This page shows how to install LegacyShot on a real machine or in a virtual
machine.

## 1. Pick the setup file

There are two setup files. They hold the same program, but for different
systems.

| File                       | Use it on                                    |
|----------------------------|----------------------------------------------|
| `LegacyShot-<ver>-setup-x86-32.exe` | Windows 95, 98, ME, NT 4.0, 2000, XP |
| `LegacyShot-<ver>-setup-x86-64.exe` | Windows XP x64 Edition              |

To see which system you have, open **Start > Run**, type `winver`, and press
Enter. The window shows the Windows version.

## 2. Copy the setup file to the machine

The setup file is small. You can move it in three ways:

- Copy it to a CD or a USB stick.
- Copy it over the network.
- Copy it with a virtual CD. See [Virtual machines](vm.md).

On Windows 95 and NT 4.0, a long file name shows as a short name.
For example, `LegacyShot-1.0.0-setup-x86-32.exe` can show as
`LEGACY~1.EXE`. This is normal.

## 3. Run the setup file

1. Double-click the setup file.
2. Read the first page and click **Next**.
3. Agree to the license and click **Next**.
4. Keep the default folder, or pick another one. Click **Next**.
5. Click **Install**.
6. Click **Finish**.

The setup adds these things:

- The program in its folder.
- A tray icon. The program starts with Windows.
- An entry in **Add or Remove Programs**.
- LegacyShot in the **Open With** list for BMP, PNG, GIF, JPEG and AVI files.

You do not need to restart the machine.

## 4. Check that it runs

1. Look for the camera icon near the clock. This is the tray icon.
2. If you do not see the icon, click the small arrow on the left of the clock.
3. Right-click the icon. The menu opens.

If the icon does not appear, start the program from the Start menu.

## 5. Take the first screenshot

1. Right-click the tray icon.
2. Pick **Capture > Full screen**.
3. The file is saved on the Desktop. The name looks like
   `LegacyShot_2026-12-12_15-30-00.png`.

## Remove the program

1. Open **Start > Settings > Control Panel > Add or Remove Programs**.
2. Pick **LegacyShot**.
3. Click **Remove**.

The setup removes the program, the tray icon and the file associations.
Your saved pictures and videos stay on the disk.

To remove the settings too, run `regedit` and delete the key
`HKCU\Software\LegacyShot`.

## Note for Windows NT 4.0

Windows NT 4.0 must have Service Pack 6a, or the program may not start.
To check, open **Start > Run**, type `winver`, and press Enter.

## Note for Windows 95

Windows 95 must be OSR2 or later. The first release (95a) has no USB support
and some DLLs are too old. If the setup stops with a missing file error,
check the Windows version.
