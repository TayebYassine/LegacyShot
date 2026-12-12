# Windows NT 4.0

This tutorial installs Windows NT 4.0 Workstation in a QEMU machine and then
installs LegacyShot.

## Machine

| Item   | Value                                  |
|--------|----------------------------------------|
| Type   | `winnt4`                               |
| RAM    | 128 MB                                 |
| Disk   | 2 GB, FAT or NTFS                      |
| CPU    | `pentium`                              |
| Video  | Cirrus                                |
| Sound  | Sound Blaster 16                      |
| KVM    | off by default, `--no-kvm` is not needed |
| ISO    | `isos/winnt4.iso`                      |

NT 4.0 setup needs its boot files near the start of the disk. A 2 GB disk
keeps it simple.

## 1. Get the ISO

Use a Windows NT 4.0 Workstation CD image. You also need Service Pack 6a
later. Put the CD here:

```
isos/winnt4.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=winnt4
```

If the CD does not boot, the machine shows a message about a missing system
disk. In that case make the three NT setup floppies from the CD with another
machine, and write them to `isos/` as `winnt4-boot1.img` and so on. The script
does not attach them by itself, so this guide expects a bootable CD image.

## 3. Install Windows NT 4.0

1. The text setup loads the drivers. Press Enter at the welcome screen.
2. Press **C** to create a partition on the free space. Use the full size.
3. Pick the new partition and press Enter.
4. Format it as NTFS, or use FAT if you want to look at the disk from Linux.
5. The setup copies the files. Press Enter to restart.
6. After the restart, the graphical part starts.
7. Click **Next**, then **Next** again at the setup type. Pick **Typical**.
8. Type your name and your company name.
9. Type the product key.
10. Type a computer name. Pick **Standalone server** or **Workstation**, in
    line with your CD.
11. Type the administrator password.
12. Make a repair disk, or skip it. Click **Next**.
13. Pick the components. The defaults are enough. Click **Next**.
14. Click **Finish**. Restart when asked.

## 4. Install Service Pack 6a

Windows NT 4.0 needs Service Pack 6a for many programs. Copy the service pack
into the machine with a CD image, or use a network later. Then run its
`UPDATE.EXE` and restart.

If you cannot get the service pack, try LegacyShot first. It may work.

## 5. Run Windows again

```bash
scripts/vm.sh run --type=winnt4
```

## 6. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=winnt4 --ship
```

In Windows NT 4.0:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup.
5. Log off and log on again if the tray icon does not appear.

## 7. Try it

1. Right-click the camera icon.
2. Pick **Capture > Window** and click a window.
3. The picture opens in the viewer.

## Limits of this machine

- No host sound.
- No shared folder.
- NT 4.0 has no USB storage driver. Use a CD image to move files.
