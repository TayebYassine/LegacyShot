# VM 

## Types and limits

| Type    | Arch   | RAM    | Disk  | Note                                      |
|---------|--------|--------|-------|-------------------------------------------|
| win95   | i386   | 64 MB  | 2 GB  | FAT16 stops at 2 GB. ACPI is off.         |
| win98   | i386   | 128 MB | 4 GB  | More than 512 MB RAM can break setup.     |
| winme   | i386   | 128 MB | 6 GB  | More than 512 MB RAM can break setup.     |
| winnt4  | i386   | 128 MB | 2 GB  | Setup needs a boot partition under 4 GB.  |
| win2k   | i386   | 256 MB | 8 GB  | Uses the `qemu32,level=1` CPU. See below. |
| winxp32 | i386   | 512 MB | 10 GB |                                           |
| winxp64 | x86_64 | 1 GB   | 12 GB | Needs the x86-64 build from `dist/`.      |

All types use IDE disks, a Cirrus VGA card, an SB16 card and a network card.
Win9x uses an AMD PCnet card. XP uses a Realtek RTL8139 card.

## Windows 2000 CPU quirk

Windows 2000 setup can hang for a long time near the start, with the default
QEMU CPU. The cause is a race in the setup code that newer CPU flags trigger.
The win2k type therefore uses `-cpu qemu32,level=1`.

## KVM

KVM is on by default only for NT 4.0, 2000 and XP. Win9x can be unstable with
KVM, so it uses software emulation. Add `--no-kvm` to any command to force
software emulation.

## Windows ISO files

There is no `--iso` option. Each type reads its own file:

```
isos/win95.iso
isos/win98.iso
isos/winme.iso
isos/winnt4.iso
isos/win2k.iso
isos/winxp32.iso
isos/winxp64.iso
```

## Run and the setup CD

From Windows 98 to XP, setup needs the CD after the first reboot. So `run`
attaches `isos/<type>.iso` as the CD, and still boots from the hard disk. This
keeps setup from getting stuck on a missing CD.

`run --ship` attaches the LegacyShot installer CD from `dist/` instead of the
Windows ISO. Run `scripts/ship.sh` first to make the installer.

## Windows 9x and [patcher9x](https://github.com/JHRobotics/patcher9x)

`scripts/vm.sh run --patch9x` attaches `isos/patcher9x.img` or
`isos/patcher9x.ima` as a floppy and boots from it. Patcher9x fixes CPU bugs in
Win9x. Boot it once, run its menu, then reboot from the hard disk.

The flag works only with `run`, and only for win95, win98 and winme.
`install` rejects it, and so do the NT based types.

## Installer CD

`scripts/vm.sh run --ship` builds a small ISO from `dist/` and attaches it as
the CD. The CD holds the setup file `LegacyShot-<version>-setup-<suffix>.exe`,
not the plain app exe. Win95 reads it as the short name `LEGACYSHOT.EXE`. If
`dist/` has no setup file, run `scripts/ship.sh` first.

## Disk files

Disks live in `vms/<type>/`. The folder is gitignored. Windows ISOs stay in
`isos/` and are never copied or committed.
