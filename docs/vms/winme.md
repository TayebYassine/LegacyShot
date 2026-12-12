# Windows ME

This tutorial installs Windows Millennium Edition in a QEMU machine and then
installs LegacyShot.

## Machine

| Item   | Value                       |
|--------|-----------------------------|
| Type   | `winme`                     |
| RAM    | 128 MB                      |
| Disk   | 6 GB, FAT32                 |
| CPU    | `pentium`                   |
| Video  | Cirrus                     |
| Sound  | Sound Blaster 16           |
| KVM    | off                         |
| ISO    | `isos/winme.iso`            |

Do not raise the RAM above 512 MB. ME setup can fail on a bigger machine.

## 1. Get the ISO

Use a Windows ME CD image that can boot.

```
isos/winme.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=winme
```

With a bootable CD you see a menu with two items:

```
1. Boot from Hard Disk
2. Boot from CD-ROM
```

Pick **2**. A second menu starts the setup:

```
1. Help
2. Start Windows ME Setup
3. Start Windows ME without CD-ROM support
```

Pick **2**.

## 3. Install Windows ME

1. The setup checks the disk and asks about a partition. Let it create one.
2. Windows restarts. Let it.
3. Format the C: drive as FAT32.
4. The setup copies the files and restarts.
5. Type your product key.
6. Pick your country, keyboard and time zone.
7. Skip the startup disk.
8. Wait for the desktop. The first start is slow.

ME has no real DOS mode. Some old tools do not run on it. LegacyShot does.

## 4. Install the CPU patch

ME can also stop with a blue screen on a fast CPU:

```bash
scripts/vm.sh run --type=winme --patch9x
```

Apply the patch, then restart with a normal `run`.

## 5. Run Windows again

```bash
scripts/vm.sh run --type=winme
```

## 6. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=winme --ship
```

In Windows ME:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup.
5. Look for the camera icon in the tray.

## 7. Try it

1. Right-click the camera icon.
2. Pick **Record > Start**.
3. Wait 10 seconds.
4. Pick **Record > Stop**.
5. Open the AVI file from the Desktop menu.

## Limits of this machine

- No host sound.
- No shared folder.
- ME restores the system from time to time. This can delete the program
  settings. It is a normal ME feature.
