# Windows 95

This tutorial installs Windows 95 in a QEMU machine and then installs
LegacyShot.

## Machine

| Item   | Value                        |
|--------|------------------------------|
| Type   | `win95`                      |
| RAM    | 64 MB                        |
| Disk   | 2 GB, FAT16                  |
| CPU    | `pentium`                    |
| Video  | Cirrus                      |
| Sound  | Sound Blaster 16            |
| KVM    | off, because Win95 is not stable with it |
| ISO    | `isos/win95.iso`             |

2 GB is the limit for a FAT16 disk with the default cluster size. Windows 95
setup cannot use a bigger disk without extra work.

## 1. Get the ISO

Use a Windows 95 OSR2 or OSR2.5 CD image that can boot. A retail CD that
cannot boot needs a boot floppy, and this script has no floppy option for
`install`.

Put the file here:

```
isos/win95.iso
```

## 2. Check the tools

```bash
scripts/vm.sh list
```

The list shows `win95` with `installed: no`. If QEMU is missing, install it as
shown in [Build from Linux](../build.md).

## 3. Make the disk and start

```bash
scripts/vm.sh install --type=win95
```

The command makes `vms/win95/disk.qcow2` and starts the machine from the CD.
The first screen is black for a few seconds. Then you see:

```
Starting Windows 95...
```

Press a key if the CD asks you to boot from it.

## 4. Install Windows 95

1. The setup asks to create a partition. Choose **Yes**.
2. Windows restarts. Let it.
3. The setup asks to format the disk. Choose **Yes**.
4. Windows restarts again. Let it.
5. The setup shows a welcome screen. Click **Continue**.
6. Read the license and click **Yes**.
7. Type your product key. Click **Next**.
8. Type a user name and a company name. Click **Next**.
9. Pick **Typical**. Click **Next**.
10. Type a computer name and a workgroup name. Click **Next**.
11. Pick your country and your keyboard. Click **Next**.
12. Pick the time zone. Click **Next**.
13. When the setup asks for a startup disk, click **Cancel**. A floppy is not
    needed.
14. Click **Finish**. Windows copies the files and restarts.

The first Windows 95 desktop can take a minute. Windows also looks for the
video card and installs a driver for the Cirrus card.

## 5. Install the CPU patch

On a fast host the machine can crash with a blue screen. To stop this:

1. Put `patcher9x.img` or `patcher9x.ima` in `isos/`.
2. Run:

   ```bash
   scripts/vm.sh run --type=win95 --patch9x
   ```

3. Apply the patch from the menu.
4. Restart with a normal `run`.

Skip this step if the machine runs well.

## 6. Run Windows again

```bash
scripts/vm.sh run --type=win95
```

Keep `isos/win95.iso` in place. Windows 95 asks for the CD when you add a
program or a driver.

## 7. Install LegacyShot

On the Linux side:

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=win95 --ship
```

Inside Windows 95:

1. Double-click **My Computer**.
2. Double-click the CD drive icon.
3. You see one file, `LEGACYSHOT.EXE`. Long names do not exist on this CD.
4. Double-click it and follow the setup.
5. Look for the camera icon near the clock.

## 8. Try it

1. Right-click the camera icon.
2. Pick **Capture > Full screen**.
3. Open **My Computer > Desktop**. The picture is there.

Windows 95 runs with 256 colors after setup. This is a good test for the
8-bit display code.

## Limits of this machine

- There is no host audio, so you cannot hear the video player.
- There is no shared folder. To move a file out, use a second CD image or the
  network later.
- 64 MB of RAM is enough for the program, but not for big AVI files.
