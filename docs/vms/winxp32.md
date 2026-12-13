![Windows](../img/windows_xp.svg)

# Windows XP 32-bit

This tutorial installs the [Windows XP Professional (32-bit)](https://betawiki.net/wiki/Windows_XP) in a QEMU machine and then installs LegacyShot.

For the 64-bit version, read [Windows XP x64](winxp64.md).

## Machine

| Item  | Value                      |
|-------|----------------------------|
| Type  | `winxp32`                  |
| RAM   | 512 MB                     |
| Disk  | 10 GB, NTFS                |
| CPU   | `pentium3`                 |
| Video | Cirrus                     |
| Sound | Sound Blaster 16           |
| KVM   | on when the host allows it |
| ISO   | `isos/winxp32.iso`         |
| Setup | `x86-32` setup file        |

## 1. Get the ISO

Use a Windows XP CD image that can boot, and rename the ISO image file to **winxp32.iso** and place it under the `isos/` folder.

## 2. Install Windows

```bash
scripts/vm.sh install --type=winxp32
```

This command will create a new disk and boot from CD. If you've installed Windows XP before, don't reinstall it unless the operating system broke itself.

The Windows setup will guide you to install the operating system, and follow every step without skipping.

## 3. Start Windows

Once Windows setup is done copying the files from the CD, boot it through the hard disk, not from the CD.

```bash
scripts/vm.sh run --type=winxp32
```

Finish every remaining setup, and once Windows lets you through the Desktop, you can shut down the system safely.

## 4. Install LegacyShot

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=winxp32 --ship
```

Once Windows is ready:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `SETUP.EXE`.
4. Answer **Yes** to install the program, then **Yes** to start it.
