# Windows 2000

This tutorial installs Windows 2000 Professional in a QEMU machine and then
installs LegacyShot.

## Machine

| Item   | Value                        |
|--------|------------------------------|
| Type   | `win2k`                      |
| RAM    | 256 MB                       |
| Disk   | 8 GB, NTFS                   |
| CPU    | `pentium3`                   |
| Video  | Cirrus                      |
| Sound  | Sound Blaster 16            |
| KVM    | on when the host allows it   |
| ISO    | `isos/win2k.iso`             |

The `pentium3` CPU is important. With a very new CPU model, the Windows 2000
setup can stop for a long time near the start, before the disk page. This is
a bug in the old setup code.

## 1. Get the ISO

Use a Windows 2000 Professional CD image that can boot.

```
isos/win2k.iso
```

## 2. Make the disk and start

```bash
scripts/vm.sh install --type=win2k
```

Press a key when the screen says **Press any key to boot from CD**.

## 3. Install Windows 2000

1. The text setup copies its files. This takes some minutes.
2. Press Enter at the welcome screen.
3. Press **C** to create a partition. Use the full disk.
4. Pick the partition and press Enter.
5. Format it as NTFS. A quick format is faster.
6. The setup copies the files and restarts.
7. Press a key to boot from the CD again when asked. The script keeps the CD
   attached for this step.
8. Click **Next** on the welcome page.
9. Let Windows find the devices and click **Next**.
10. Pick your region and keyboard. Click **Next**.
11. Type your name and your company name.
12. Type the product key.
13. Type a computer name and an administrator password.
14. Set the date, the time and the time zone.
15. Let Windows install the network parts. Pick **Typical settings**.
16. Pick **No, this computer is not on a network**, or a workgroup. This does
    not matter for LegacyShot.
17. Click **Finish**. Restart when asked.

## 4. Run Windows again

```bash
scripts/vm.sh run --type=win2k
```

## 5. Install LegacyShot

```bash
make all
scripts/ship.sh
scripts/vm.sh run --type=win2k --ship
```

In Windows 2000:

1. Open **My Computer**.
2. Open the CD drive.
3. Double-click `LEGACYSHOT.EXE`.
4. Follow the setup.
5. Log off and log on again if the tray icon does not show.

## 6. Try it

1. Right-click the camera icon.
2. Pick **Capture > Full screen**.
3. Open the file from the Desktop.
4. Open the video player with an AVI file.

## If the setup hangs

If the text page stops at "Setup is starting Windows 2000" for more than ten
minutes:

1. Close the QEMU window.
2. Delete the disk:

   ```bash
   scripts/vm.sh uninstall --type=win2k
   ```

3. Make it again with `scripts/vm.sh install --type=win2k`.
4. Add `--no-kvm` if the host CPU is very new:

   ```bash
   scripts/vm.sh install --type=win2k --no-kvm
   ```

## Limits of this machine

- No host sound.
- No shared folder.
- The network card uses the AMD PCnet driver from the Windows CD.
