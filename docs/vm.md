# Virtual machines

You can test LegacyShot on every supported Windows version without a real old
computer. The script `scripts/vm.sh` makes a QEMU virtual machine for each
version. It needs no root rights and no `sudo`.

This page explains the common parts. Each Windows version has its own tutorial:

- [Windows 95](vms/win95.md)
- [Windows 98](vms/win98.md)
- [Windows ME](vms/winme.md)
- [Windows NT 4.0](vms/winnt4.md)
- [Windows 2000](vms/win2k.md)
- [Windows XP](vms/winxp32.md)
- [Windows XP x64](vms/winxp64.md)

## What the script does

| Command                          | Result                              |
|----------------------------------|-------------------------------------|
| `scripts/vm.sh help`             | Show all options                    |
| `scripts/vm.sh list`             | Show the seven types and their state|
| `scripts/vm.sh install --type=<t>` | Make a disk and boot the setup CD |
| `scripts/vm.sh run --type=<t>`   | Start the machine from the disk     |
| `scripts/vm.sh run --type=<t> --ship` | Attach the LegacyShot setup CD |
| `scripts/vm.sh run --type=<t> --patch9x` | Boot the patcher9x floppy  |
| `scripts/vm.sh uninstall --type=<t>` | Delete all files of one type    |

Options for `install`: `--force` replaces an old disk, `--vga=<m>` picks the
video card, `--no-kvm` turns off KVM.

Options for `run`: `--ship` attaches the LegacyShot CD, `--patch9x` boots the
patcher9x floppy, `--sound` adds the sound card, `--no-net` starts without a
network card, `--vga=<m>` picks the video card, `--no-kvm` turns off KVM.

## The seven types

| Type      | Arch   | RAM    | Disk  | CPU      | KVM  | Note                                   |
|-----------|--------|--------|-------|----------|------|----------------------------------------|
| `win95`   | i386   | 64 MB  | 2 GB  | pentium  | no   | FAT16 stops at 2 GB. ACPI is off.      |
| `win98`   | i386   | 128 MB | 4 GB  | pentium  | no   | More than 512 MB RAM can break setup.  |
| `winme`   | i386   | 128 MB | 6 GB  | pentium  | no   | More than 512 MB RAM can break setup.  |
| `winnt4`  | i386   | 128 MB | 2 GB  | pentium  | no   | Setup needs a boot partition under 4 GB.|
| `win2k`   | i386   | 256 MB | 8 GB  | pentium3 | yes  | A newer CPU can hang the setup.        |
| `winxp32` | i386   | 512 MB | 10 GB | pentium3 | yes  |                                        |
| `winxp64` | x86_64 | 1 GB   | 12 GB | qemu64   | yes  | Needs the x86-64 build from `dist/`.   |

Every type uses:

- An IDE hard disk with a qcow2 file.
- A Cirrus VGA card. `--vga=cirrus-noblit` uses the same card without its
  2D engine, and `--vga=std` uses the standard VGA card.
- A Sound Blaster 16 card at install. At run it comes only with `--sound`.
- A network card: AMD PCnet for Win9x and NT, Realtek RTL8139 for XP.

The sound card can make the QEMU window stop for a few seconds on Windows 98
and 2000. That is why `run` leaves it out by default. Add `--sound` only when
the test needs sound.

The date and time of the machine follow the host clock.

## The ISO files

The script has no `--iso` option. Each type reads its own file:

```
isos/win95.iso
isos/win98.iso
isos/winme.iso
isos/winnt4.iso
isos/win2k.iso
isos/winxp32.iso
isos/winxp64.iso
```

The `isos/` folder is in `.gitignore`. Never commit an ISO: it is large and
it is not free to share.

Use a normal retail or OEM CD image. A CD that boots by itself is much easier.
If your image does not boot, the tutorials show what to do.

## Install Windows

These steps are the same for all types.

1. Put the ISO in `isos/` with the right name.
2. Run the install command, for example:

   ```bash
   scripts/vm.sh install --type=win98
   ```

3. A QEMU window opens and the machine starts from the CD.
4. Install Windows in that window. The page of your version has the details.
5. When Windows asks to restart, let it restart.
6. After the last restart, close the window. QEMU stops the machine when you
   close the window, like the power button.

The disk stays in `vms/<type>/disk.qcow2`. The next `run` starts from it.

## Work with the QEMU window

| Key               | Result                                     |
|-------------------|--------------------------------------------|
| Ctrl+Alt+G        | Free the mouse and the keyboard            |
| Ctrl+Alt+F        | Full screen on and off                     |
| Close the window  | Stop the machine at once                   |

The mouse is captured inside the window. Press Ctrl+Alt+G to get it back.

## Run the machine again

```bash
scripts/vm.sh run --type=win98
```

`run` attaches the Windows ISO as the CD, even after setup. Windows 98, ME,
2000 and XP need the CD after the first restart. Without it, setup stops.

To boot from the hard disk only, remove the ISO from `isos/`. The script then
stops with an error, so use a full path copy of the script only if you know
what you do. For normal use, keep the ISO in place.

## Put LegacyShot in the machine

You need a setup file first:

```bash
make all
scripts/ship.sh
```

Then start the machine with the installer CD:

```bash
scripts/vm.sh run --type=win98 --ship
```

The script copies `dist/LegacyShot-<ver>-setup-x86-32.exe` to a small CD image
as `LEGACYSHOT.EXE`. For `winxp64` it uses the x86-64 setup file.

Inside Windows:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Install as shown in [Install on Windows](install.md).

On Windows 95 the file shows as `LEGACYSHOT.EXE` because the CD uses short
names only.

## Test the sound and the video player

Add the SB16 card with `--sound`:

```bash
scripts/vm.sh run --type=win98 --ship --sound
```

The card is there from install, so Windows already has its driver.

QEMU still runs without host sound (`-audiodev none`). So the guest can play
sound and LegacyShot can capture it, but you cannot hear it on the host. The
sound card can also stop the QEMU window for a few seconds. To test the volume
slider by ear, use a real machine.

## Windows 9x and patcher9x

Windows 95, 98 and ME can crash on fast CPUs with a large cache. The program
[patcher9x](https://github.com/JHRobotics/patcher9x) fixes this.

1. Put `patcher9x.img` or `patcher9x.ima` in `isos/`.
2. Start the machine and boot the floppy:

   ```bash
   scripts/vm.sh run --type=win98 --patch9x
   ```

3. Run the patcher menu and apply the patch.
4. Restart from the hard disk with a normal `run`.

The flag works only with `run`, and only for `win95`, `win98` and `winme`.
`install` rejects it, and so do the NT based types.

## Disk files and cleanup

Disks live in `vms/<type>/`. The folder is gitignored. A disk file grows only
as Windows writes to it.

To delete one machine:

```bash
scripts/vm.sh uninstall --type=win98
```

The command asks for `yes` first.

To copy a fresh disk before a test, copy `vms/<type>/disk.qcow2` and put it
back later. This is faster than a new Windows setup.

## Limits

- No shared folder and no clipboard between host and guest.
- No network setup is needed. LegacyShot works without a network.
- No 3D acceleration. Use the Cirrus card only.
- A machine with no KVM is slow. A Windows 98 setup can take 20 to 40 minutes.
