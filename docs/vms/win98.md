# Windows 98

This tutorial installs Windows 98 in a QEMU machine and then installs
LegacyShot.

## Machine

| Item   | Value                       |
|--------|-----------------------------|
| Type   | `win98`                     |
| RAM    | 128 MB                      |
| Disk   | 4 GB, FAT32                 |
| CPU    | `pentium`                   |
| Video  | Cirrus                     |
| Sound  | Sound Blaster 16           |
| KVM    | off, because Win98 is not stable with it |
| ISO    | `isos/win98.iso`            |

Do not raise the RAM above 512 MB. Windows 98 setup can stop with a memory
error on a bigger machine.

## 1. Get the ISO

Use a Windows 98 or 98 Second Edition CD image that can boot.

```
isos/win98.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=win98
```

A QEMU window opens. With a bootable CD you see this menu:

```
1. Start Windows 98 Setup from CD-ROM
2. Start computer with CD-ROM support
3. Start computer without CD-ROM support
```

Pick **1** and press Enter.

## 3. Install Windows 98

1. The setup checks the disk. Press Enter to continue.
2. The setup asks about a partition. Let it create one on the free space.
3. Windows restarts. Let it.
4. Confirm the format of the C: drive as FAT32.
5. The setup copies the files and restarts twice.
6. Type your product key when asked.
7. Pick your country, keyboard and time zone.
8. Create a startup disk when asked, or click **Cancel**.
9. Wait for the first Windows desktop.

The setup can take 20 to 40 minutes without KVM. The window looks frozen for
some minutes. This is normal.

## 4. Install the CPU patch

On a fast CPU, Windows 98 can stop with a blue screen. To stop this:

```bash
scripts/vm.sh run --type=win98 --patch9x
```

Apply the patch from the menu, then restart with a normal `run`.

## 5. Run Windows again

```bash
scripts/vm.sh run --type=win98
```

Windows 98 needs the CD for some driver changes. Keep the ISO in `isos/`.

## 6. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=win98 --ship
```

In Windows 98:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup.
5. Right-click the desktop and pick **Refresh** if the Start menu does not
   show the program.

## 7. Try it

1. Right-click the camera icon in the tray.
2. Pick **Capture > Region** and drag a box.
3. The file goes to the Desktop.

To test the video player, copy an AVI file with PCM sound into the machine
with a second CD image. The machine has no host audio, so you cannot hear it.

## Limits of this machine

- No host sound.
- No shared folder.
- 128 MB of RAM is enough for a short recording.
