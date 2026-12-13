![Windows](../img/windows_2000.svg)

# Windows 2000

This tutorial installs [Windows 2000 Professional](https://betawiki.net/wiki/Windows_2000) in a QEMU machine and then installs LegacyShot.

## Machine

| Item   | Value            |
|--------|------------------|
| Type   | `win2k`          |
| RAM    | 256 MB           |
| Disk   | 8 GB, NTFS       |
| CPU    | `pentium3`       |
| Video  | Cirrus           |
| Sound  | Sound Blaster 16 |
| KVM    | On               |
| ISO    | `isos/win2k.iso` |

The `pentium3` CPU is important. With a very new CPU model, the Windows 2000 setup can stop for a long time near the start.

## 1. Get the ISO

Use a Windows 2000 Professional CD image that can boot, and rename the ISO image file to **win2k.iso** and place it under the `isos/` folder.

## 2. Install Windows

```bash
scripts/vm.sh install --type=win2k
```

This command will create a new disk and boot from CD. If you've installed Windows 2000 before, don't reinstall it unless the operating system broke itself.

The Windows setup will guide you to install the operating system, and follow every step without skipping.

## 3. Start Windows

Once Windows setup is done copying the files from the CD, boot it through the hard disk, not from the CD.

```bash
scripts/vm.sh run --type=win2k
```

Finish every remaining setup, and once Windows lets you through the Desktop, you can shut down the system safely.

## 4. Install LegacyShot

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=win2k --ship
```

Once Windows is ready:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `SETUP.EXE`.
4. Answer **Yes** to install the program, then **Yes** to start it.
