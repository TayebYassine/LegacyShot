![Windows](../img/windows_nt_4.svg)

# Windows NT 4.0

This tutorial installs [Windows NT 4.0](https://betawiki.net/wiki/Windows_NT_4.0) in a QEMU machine and then installs LegacyShot.

## Machine

| Item   | Value             |
|--------|-------------------|
| Type   | `winnt4`          |
| RAM    | 128 MB            |
| Disk   | 2 GB, FAT or NTFS |
| CPU    | `pentium`         |
| Video  | Cirrus            |
| Sound  | Sound Blaster 16  |
| KVM    | Off               |
| ISO    | `isos/winnt4.iso` |

NT 4.0 setup needs its boot files near the start of the disk. A 2 GB disk
keeps it simple.

## 1. Get the ISO

Use a Windows NT 4.0 CD image that can boot, and rename the ISO image file to **winnt4.iso** and place it under the `isos/` folder.

## 2. Install Windows

```bash
scripts/vm.sh install --type=winnt4
```

This command will create a new disk and boot from CD. If you've installed Windows NT 4.0 before, don't reinstall it unless the operating system broke itself.

The Windows setup will guide you to install the operating system, and follow every step without skipping.

## 3. Start Windows

Once Windows setup is done copying the files from the CD, boot it through the hard disk, not from the CD.

```bash
scripts/vm.sh run --type=winnt4
```

Finish every remaining setup, and once Windows lets you through the Desktop, you can shut down the system safely.

## 4. Install LegacyShot

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=winnt4 --ship
```

Once Windows is ready:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `SETUP.EXE`.
4. Answer **Yes** to install the program, then **Yes** to start it.
