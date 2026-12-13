# Virtual machines

You can test LegacyShot on every supported Windows version without a real old computer. The script `scripts/vm.sh` makes a QEMU virtual machine for each version.

## Screenshots

You can take a picture of the screen of a running VM:

```sh
scripts/vm.sh screenshot --type=win95
```

The script writes `vms/win95.png`. The VM must be started by `scripts/vm.sh`.
Use `--name=<n>` to choose another file name: `vms/<n>.png`.

## Common parts

This page explains the common parts. Each Windows version has its own tutorial:

- [Windows 95](vms/win95.md)
- [Windows 98](vms/win98.md)
- [Windows ME](vms/winme.md)
- [Windows NT 4.0](vms/winnt4.md)
- [Windows 2000](vms/win2k.md)
- [Windows XP](vms/winxp32.md)
- [Windows XP x64](vms/winxp64.md)
