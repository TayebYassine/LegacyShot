# Build from Linux

You can build LegacyShot on Linux. You cannot build it on Windows without extra work.

The build makes two exe files:

- A 32-bit exe for Windows 95, 98, ME, NT 4.0, 2000 and XP.
- A 64-bit exe for Windows XP x64 Edition.

## Tools

| Tool                                   | Used for          |
|----------------------------------------|-------------------|
| Open Watcom v2 (`wcc386`, `wlink`, `wrc`) | 32-bit build   |
| `x86_64-w64-mingw32-gcc`               | 64-bit build      |
| `mformat`, `mcopy` (mtools)            | Floppy images     |
| `xorriso` or `genisoimage`             | CD image          |
| `qemu-system-i386`, `qemu-system-x86_64`, `qemu-img` | Virtual machines |
| `clang-format`                         | `make format`     |
| `shellcheck`                           | `make lint`       |
| `wine`                                 | Quick tests       |

## Install the tools

The test machine was Linux Mint 22.3 (Ubuntu 24.04 base).

```bash
sudo apt update
sudo apt install -y \
  build-essential binutils git mingw-w64 mtools \
  qemu-system-x86 qemu-utils xorriso \
  clang-format shellcheck wine wget xz-utils
```

Open Watcom is not in APT. Download the snapshot and set the environment:

```bash
sudo mkdir -p /opt/watcom
wget -O /tmp/ow-snapshot.tar.xz \
  https://github.com/open-watcom/open-watcom-v2/releases/download/Current-build/ow-snapshot.tar.xz
sudo tar -xf /tmp/ow-snapshot.tar.xz -C /opt/watcom
rm /tmp/ow-snapshot.tar.xz

if ! grep -q 'WATCOM=/opt/watcom' ~/.bashrc; then
  cat <<'EOF' >> ~/.bashrc

export WATCOM=/opt/watcom
export PATH="$WATCOM/binl64:$WATCOM/binl:$PATH"
export EDPATH="$WATCOM/eddat"
export WIPFC="$WATCOM/wipfc"
export INCLUDE="$WATCOM/h:$WATCOM/h/nt"
EOF
fi

source ~/.bashrc
```

The Makefile finds Watcom in `~/opt/watcom` or `/opt/watcom`. To use another folder, run `make WATCOM=/your/watcom`.

## Make targets

| Target           | Result                                  |
|------------------|-----------------------------------------|
| `make`           | Build the 32-bit and the 64-bit exe      |
| `make x86-32`    | Build the 32-bit exe only                |
| `make x86-64`    | Build the 64-bit exe only                |
| `make format`    | Format the C code                        |
| `make format-check` | Check the format, change no file      |
| `make lint`      | Check the shell scripts                  |
| `make imports`   | Check the imported DLL functions         |
| `make installer` | Build the setup files and the install media |
| `make check`     | Run format-check, lint and imports       |
| `make clean`     | Delete the build and dist folders        |

## Build and package

```bash
make all
scripts/ship.sh
```

`make all` writes the exe files to `dist/`.
`scripts/ship.sh` writes the setup files and the install media to `dist/`:

```
dist/LegacyShot-<ver>-setup-x86-32.exe
dist/LegacyShot-<ver>-setup-x86-64.exe
dist/LegacyShot-<ver>-floppy-x86-32.ima
dist/LegacyShot-<ver>-floppy-x86-32.img
dist/LegacyShot-<ver>-floppy-x86-64.ima
dist/LegacyShot-<ver>-floppy-x86-64.img
dist/LegacyShot-<ver>-cd.iso
```

### The install media

Old Windows systems cannot reach the internet, and Windows 95 and 98 cannot read a USB stick. The media files give these systems a way in:

| File | Use |
|------|-----|
| `.ima` and `.img` | One 1.44 MB floppy. The two files are the same. Write one to a floppy disk with a program such as `dd`, Win32DiskImager or Rufus. |
| `.iso` | One CD. Burn it as a normal data CD. |

The floppy and the CD use short 8.3 names, because Windows 95 and NT 4 0 do not read long names from a CD. `README.TXT` on each medium says which file to run.

Each medium holds these files:

| File | What it is |
|------|------------|
| `SETUP.EXE` | Setup for 32-bit Windows |
| `SETUP64.EXE` | Setup for XP x64 (CD only) |
| `RUN32.EXE` | The 32-bit program, with no setup |
| `RUN64.EXE` | The 64-bit program, with no setup (CD only) |

`SETUP.EXE` is a Watcom 386 build with the program inside it as a resource. It copies the program, writes the registry entries and makes the Start menu shortcuts. It holds no CMOV or SSE instructions, so it runs on a 486 and on every newer CPU. The setup file for XP x64 is also a 32-bit exe, because XP x64 can run 32-bit programs.

`RUN32.EXE` and `RUN64.EXE` are the bare program. They are on the media for users who want no setup.

## Rules that the build keeps

The build fails if the code breaks one of these rules:

- No C runtime library (`msvcrt.dll`). The 64-bit build has its own start code and its own memory functions.
- Only the DLLs on the allow list in `scripts/check_imports.sh`.
- PE OS version 4.0 for the 32-bit exe, 5.2 for the 64-bit exe.
- C89 code that builds with `-Wall -Wextra -Werror`.

Run `make check` before you send a change.

## Build the docs

The docs use MkDocs with the Material theme.

```bash
python3 -m venv .venv-docs
. .venv-docs/bin/activate
pip install -r requirements-docs.txt
mkdocs serve
```

Open <http://127.0.0.1:8000>. The GitHub workflow `Docs` publishes the site when a push changes a file in `docs/`.
