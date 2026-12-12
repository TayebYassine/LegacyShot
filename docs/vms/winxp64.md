# Windows XP x64

This tutorial installs Windows XP Professional x64 Edition in a QEMU machine
and then installs LegacyShot.

The 64-bit build of LegacyShot is only for this system. The 32-bit exe runs on
32-bit Windows, not here.

## Machine

| Item   | Value                        |
|--------|------------------------------|
| Type   | `winxp64`                    |
| RAM    | 1 GB                         |
| Disk   | 12 GB, NTFS                  |
| CPU    | `qemu64`                     |
| Video  | Cirrus                      |
| Sound  | Sound Blaster 16            |
| KVM    | on when the host allows it   |
| ISO    | `isos/winxp64.iso`           |
| Setup  | `x86-64` setup file          |

The script starts `qemu-system-x86_64` for this type. The other types use
`qemu-system-i386`.

## 1. Get the ISO

Use a Windows XP Professional x64 Edition CD image that can boot. This is a
different CD from the 32-bit one.

```
isos/winxp64.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=winxp64
```

Press a key when the screen says **Press any key to boot from CD**.

## 3. Install Windows XP x64

1. Press Enter at the welcome screen.
2. Press **F8** to agree to the license.
3. Press **C** to create a partition. Use the full disk.
4. Pick the partition and press Enter.
5. Format it as NTFS. A quick format is faster.
6. The setup copies files and restarts.
7. Press a key to boot from the CD again when asked.
8. The graphical setup starts. Click **Next**.
9. Set the region and the keyboard. Click **Next**.
10. Type your name and your company name.
11. Type the product key.
12. Type a computer name and an administrator password.
13. Set the date, the time and the time zone.
14. Pick **Typical settings** for the network.
15. Pick a workgroup. This does not matter for LegacyShot.
16. Let Windows restart and log on.

The first start is slower than on the 32-bit XP, because more files load.

## 4. Run Windows again

```bash
scripts/vm.sh run --type=winxp64
```

## 5. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=winxp64 --ship
```

The script picks the x86-64 setup file for this type. In Windows:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup.
5. Look for the camera icon in the tray.

## 6. Try it

1. Right-click the camera icon.
2. Pick **Capture > Region** and drag a box.
3. The picture opens in the viewer.

The picture and video code is the same on both builds. The 64-bit build only
has its own start code and memory functions.

## If the program does not start

Check that the setup file name has `x86-64` in it. A 32-bit setup file on
this machine installs a 32-bit exe, and that exe does not run here.

## Limits of this machine

- No host sound.
- No shared folder.
- The machine needs about 8 GB of free disk space on the host.
