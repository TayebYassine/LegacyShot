![Windows](../img/windows_98.svg)

# Windows 98

This tutorial installs [Windows 98](https://betawiki.net/wiki/Windows_98) in a QEMU machine and then installs LegacyShot.

## Machine

| Item   | Value            |
|--------|------------------|
| Type   | `win98`          |
| RAM    | 128 MB           |
| Disk   | 4 GB, FAT32      |
| CPU    | `pentium`        |
| Video  | Cirrus           |
| Sound  | Sound Blaster 16 |
| KVM    | Off              |
| ISO    | `isos/win98.iso` |

Do not raise the RAM above 512 MB. Windows 98 setup can stop with a memory
error on a bigger machine.

## 1. Get the ISO

Use a Windows 98 Second Edition (SE) CD image that can boot, and rename the ISO image file to **win98.iso** and place it under the `isos/` folder.

## 2. Install Windows

```bash
scripts/vm.sh install --type=win98
```

This command will create a new disk and boot from CD. If you've installed Windows 98 before, don't reinstall it unless the operating system broke itself.

The Windows setup will guide you to install the operating system, and follow every step without skipping.

## 3. Install the CPU patch

On a host machine, the CPU might be too new for Windows 98, so you will have to apply patches on the system files using the [patcher9x](https://github.com/JHRobotics/patcher9x) tool.

1. Get patcher9x floppy image from [https://github.com/JHRobotics/patcher9x/releases](https://github.com/JHRobotics/patcher9x/releases).
2. Put **patcher9x.img** or **patcher9x.ima** in `isos/` folder.
3. Run:

   ```bash
   scripts/vm.sh run --type=win98 --patch9x
   ```

4. Run the `patch9x` command and follow the menu.
5. Once the patches applied, restart the machine without the `--patch9x` flag from the run command.

## 4. Start Windows

Once Windows setup is done copying the files from the CD and the patcher9x patches applied, boot it through the hard disk, not from the CD.

```bash
scripts/vm.sh run --type=win98
```

Finish every remaining setup, and once Windows lets you through the Desktop, you can shut down the system safely.

## 5. Install LegacyShot

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=win98 --ship
```

Once Windows is ready:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `SETUP.EXE`.
4. Answer **Yes** to install the program, then **Yes** to start it.
