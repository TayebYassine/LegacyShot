# Troubleshooting

## The tray icon does not show

1. Click the small arrow on the left of the clock. Windows XP and 2000 hide new icons there.
2. Start the program again from the Start menu.
3. Check that only one copy runs. The program closes a second copy by itself.

## The setup file does not start

| Symptom                              | Fix                              |
|--------------------------------------|----------------------------------|
| "This program requires Windows NT"    | Use the `x86-32` setup file.     |
| "not a valid Win32 application"       | Use the `x86-64` file on XP x64 only. |
| Missing DLL message                   | Install Service Pack 6a on NT 4.0. |
| The window opens and closes at once   | Start it from a command prompt to see the error. |

## The program does not show the picture

On Windows 95 and 98, the desktop can be 256 colors. Some pictures have more colors. The viewer still opens them, but the colors can look wrong. Change the color depth in **Display Properties**, or let the program save in 8-bit.

## A capture is black

Some old programs draw directly into the screen memory. The standard capture code cannot always read that memory. Try **Capture > Window** instead.

## The QEMU window stops for a few seconds

On Windows 98 and Windows 2000 the QEMU window can stop for a few seconds. The operating system keeps running. This is a problem of the emulated hardware, not a LegacyShot problem. Opening the Control Panel is one action that can start it.

Check the video card first, because the QEMU window paints what the guest draws:

1. Start the machine with `--vga=cirrus-noblit`. This is the Cirrus card without its 2D engine. Windows still finds the same card.

   ```bash
   scripts/vm.sh run --type=win2k --vga=cirrus-noblit
   ```

2. If the stops are gone, keep this option. If not, try `--vga=std`.

   ```bash
   scripts/vm.sh run --type=win2k --vga=std
   ```

   The standard VGA card gives 640x480 with 16 colors until you install a driver for it. Windows may ask for the video driver at the first start.

3. If the stops are still there, test the network card with `--no-net`, and the sound card with `--no-sound`.

Every start adds the sound card, so the recorder has a device and the sound driver stays ready. Use `--no-sound` to leave it out. The `install` command uses the Cirrus card unless you give `--vga`.

To see the QEMU messages, start QEMU from a terminal. Lines like `main-loop: WARNING: I/O thread spun` or `sb16: warning:` help to find the slow part.

## No sound in a recording

Check that **Capture sound** is on in the **Record** tab of the Preferences window.

The recorder needs a recording input. To record the sound of the computer, the input must be **Stereo Mix** (or **What U Hear**). To show it:

1. Open **Control Panel > Sounds and Audio Devices**.
2. Click **Volume** on the **Audio** tab.
3. Open **Options > Properties**.
4. Tick **Stereo Mix**, then click **OK**.
5. In the mixer, untick **Mute** under **Stereo Mix**.

On Windows 95, 98 and ME the names and the steps are a little different. Look for the mixer in **Start > Programs > Accessories > Multimedia**.

If the recorder shows "The sound device could not be opened.", the computer has no free input, or another program holds it.

## No sound in the video player

Check these points:

1. Is the file an AVI file?
2. Does the file hold a PCM sound track? The player supports no other sound format, for example no MP3.
3. Is the volume slider greyed out? Then the file has no PCM sound.

## The volume slider does nothing

Move the slider during play. The new level is used at the next sound buffer, about a quarter of a second later.

## The VM starts the Windows setup from the CD

The hard disk did not start, so the BIOS started the Windows CD.

Do not continue the setup. It can write over the installed Windows.

1. Press ESC to leave the setup, then close the QEMU window.
2. Start the machine again: `scripts/vm.sh run --type=<t>`. It starts from
   the hard disk.
3. Press F8 while Windows starts, and pick **Last Known Good Configuration**.
4. If the disk still does not start, start from the Windows CD, press R for
the Recovery Console, and run `chkdsk /p`. If the disk has no start record,
run `fixboot` after that.

A hard reset while Windows writes to the disk can damage the file system.
Close Windows with **Shut Down** when you can. A blue screen comes from the
display driver or from the emulated hardware, not from a normal program.

## The recorder makes a broken file

Press **Stop** before you quit the program. A running recording is closed when you quit, but a power loss leaves a broken file.

## The virtual machine is very slow

- Check `/dev/kvm` on the host. It must be readable and writable.
- Win9x types never use KVM. This is on purpose.
- `scripts/vm.sh list` shows if KVM is on for each type.

## "missing iso" error

The script reads `isos/<type>.iso`. Rename your CD image to that name. Example: `isos/winxp32.iso`.

## "installer missing" error

Run `make all` and `scripts/ship.sh` first. Then try `scripts/vm.sh run --type=<t> --ship` again.

## Build errors

If `make` says `missing Open Watcom`, set `WATCOM`, or install Watcom to
`/opt/watcom`. Run `make check` to find format, lint and import problems.

## The docs do not build

```bash
python3 -m venv .venv-docs
. .venv-docs/bin/activate
pip install -r requirements-docs.txt
mkdocs build
```

The site is written to `site/`. The folder is gitignored.
