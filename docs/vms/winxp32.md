# Windows XP

This tutorial installs the 32-bit Windows XP Professional in a QEMU machine
and then installs LegacyShot.

## Machine

| Item   | Value                        |
|--------|------------------------------|
| Type   | `winxp32`                    |
| RAM    | 512 MB                       |
| Disk   | 10 GB, NTFS                  |
| CPU    | `pentium3`                   |
| Video  | Cirrus                      |
| Sound  | Sound Blaster 16            |
| KVM    | on when the host allows it   |
| ISO    | `isos/winxp32.iso`           |
| Setup  | `x86-32` setup file          |

For the 64-bit XP, read [Windows XP x64](winxp64.md).

## 1. Get the ISO

Use a Windows XP Professional CD image that can boot, with Service Pack 2 or
Service Pack 3.

```
isos/winxp32.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=winxp32
```

Press a key when the screen says **Press any key to boot from CD**.

## 3. Install Windows XP

1. The text setup loads its drivers. Press Enter at the welcome screen.
2. Press **F8** to agree to the license.
3. Press **C** to create a partition. Use the full disk.
4. Pick the partition and press Enter.
5. Format it as NTFS. A quick format is faster.
6. The setup copies files and restarts. Let it.
7. Press a key to boot from the CD again when asked.
8. The graphical setup starts. Click **Next**.
9. Set the region and the keyboard. Click **Next**.
10. Type your name and your company name.
11. Type the product key.
12. Type a computer name and an administrator password.
13. Set the date, the time and the time zone.
14. Pick **Typical settings** for the network.
15. Pick a workgroup. This does not matter for LegacyShot.
16. Let Windows restart.
17. At the welcome screen, click your user name to log on.
18. Click **Next** through the first-start pages. Skip the registration and
    the Internet setup.

Windows may show a message about the display driver. The Cirrus card works
with the standard VGA driver, so this is normal.

## 4. Run Windows again

```bash
scripts/vm.sh run --type=winxp32
```

## 5. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=winxp32 --ship
```

In Windows XP:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup. Windows XP may show a warning about an unknown publisher.
   Click **Run**.
5. Look for the camera icon in the tray.

## 6. Try it

1. Right-click the camera icon.
2. Pick **Record > Start**.
3. Wait a few seconds and pick **Record > Stop**.
4. Open the AVI file from the Desktop.

To test the sound, copy an AVI file with PCM sound into the machine. The
machine has no host audio, so you cannot hear it.

## Note on activation

The machine has no network, so Windows XP cannot activate itself. It runs for
30 days without activation. Make a copy of `vms/winxp32/disk.qcow2` after the
setup, and put it back when the 30 days are over.

## Limits of this machine

- No host sound.
- No shared folder.
- 512 MB of RAM is enough for a full screen recording.
