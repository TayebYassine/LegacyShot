#!/usr/bin/env bash
# LegacyShot VM helper. QEMU only, no sudo needed.
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd -- "$SCRIPT_DIR/.." && pwd)
ISOS="$ROOT/isos"
VMS="$ROOT/vms"
DIST="$ROOT/dist"

TYPES="win95 win98 winme winnt4 win2k winxp32 winxp64"
NO_KVM=0

usage() {
    cat <<'EOF'
LegacyShot VM helper (QEMU, no sudo)

usage:
  scripts/vm.sh help
  scripts/vm.sh list
  scripts/vm.sh install --type=<t> [--force] [--vga=<m>] [--no-kvm]
  scripts/vm.sh run --type=<t> [--patch9x] [--ship] [--no-sound] [--no-net]
                            [--vga=<m>] [--no-kvm]
  scripts/vm.sh screenshot --type=<t> [--name=<n>]
  scripts/vm.sh uninstall --type=<t>

types: win95 win98 winme winnt4 win2k winxp32 winxp64

Windows ISO: isos/<type>.iso (example: --type=win98 uses isos/win98.iso)
--patch9x  run only: attach patcher9x.img or patcher9x.ima from isos/
           and boot it (win95, win98 and winme only)
--ship     run only: attach the LegacyShot installer CD from dist/
           instead of the Windows ISO
--no-sound run only: leave the SB16 sound card out, for tests. Every start
           adds the card, so the recorder and the player have a sound device.
           Its emulation can stop QEMU for a few seconds on Windows 98 and
           2000
--no-net   run only: start without a network card, for tests
--vga=<m>  video card: cirrus (default), cirrus-noblit or std.
           cirrus-noblit is the Cirrus card without its 2D engine. Use it
           when the QEMU window stops for seconds on Windows 98 or 2000
--force    replace an existing disk on install
--no-kvm   use pure software emulation

screenshot:
  Takes a picture of the screen of a running VM and writes vms/<type>.png.
  --name=<n>  use another file name: vms/<n>.png
  The VM must be started by this script after the screenshot support.

Disks live in vms/<type>/. Windows ISOs stay in isos/.
EOF
}

die() {
    printf 'error: %s\n' "$*" >&2
    exit 1
}

is_type() {
    case " $TYPES " in
    *" $1 "*) return 0 ;;
    *) return 1 ;;
    esac
}

load_type() {
    CPU=""
    case "$1" in
    win95) ARCH=i386 RAM=64 DISK=2G NIC=pcnet KVM_OK=0 MACHINE="pc,acpi=off" CPU="pentium" ;;
    win98) ARCH=i386 RAM=128 DISK=4G NIC=pcnet KVM_OK=0 MACHINE="pc" CPU="pentium" ;;
    winme) ARCH=i386 RAM=128 DISK=6G NIC=pcnet KVM_OK=0 MACHINE="pc" CPU="pentium" ;;
    winnt4) ARCH=i386 RAM=128 DISK=2G NIC=pcnet KVM_OK=0 MACHINE="pc" CPU="pentium" ;;
    win2k) ARCH=i386 RAM=256 DISK=8G NIC=pcnet KVM_OK=1 MACHINE="pc" CPU="pentium3" ;;
    winxp32) ARCH=i386 RAM=512 DISK=10G NIC=rtl8139 KVM_OK=1 MACHINE="pc" CPU="pentium3" ;;
    winxp64) ARCH=x86_64 RAM=1024 DISK=12G NIC=rtl8139 KVM_OK=1 MACHINE="pc" CPU="qemu64" ;;
    *) die "unknown type: $1" ;;
    esac
}

qemu_bin() {
    if [ "$ARCH" = "x86_64" ]; then
        echo qemu-system-x86_64
    else
        echo qemu-system-i386
    fi
}

kvm_ok() {
    [ -c /dev/kvm ] && [ -r /dev/kvm ] && [ -w /dev/kvm ]
}

find_patch_image() {
    local name
    for name in patcher9x.img patcher9x.ima; do
        if [ -f "$ISOS/$name" ]; then
            echo "$ISOS/$name"
            return 0
        fi
    done
    return 1
}

monitor_sock() {
    echo "$VMS/$1/monitor.sock"
}

# Give one command to the QEMU monitor of a running VM. QEMU answers with
# its prompt "(qemu)" when the command is done.
monitor_send() {
    python3 - "$1" "$2" <<'PY'
import socket, sys


def read_until_prompt(s):
    buf = b""
    s.settimeout(0.5)
    while b"(qemu)" not in buf:
        try:
            data = s.recv(65536)
        except socket.timeout:
            break
        if not data:
            break
        buf += data
    return buf


path, cmd = sys.argv[1], sys.argv[2]
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.settimeout(20)
s.connect(path)
read_until_prompt(s)
s.sendall((cmd + "\n").encode("utf-8"))
s.settimeout(15)
buf = b""
while b"(qemu)" not in buf:
    try:
        data = s.recv(65536)
    except socket.timeout:
        break
    if not data:
        break
    buf += data
s.close()
text = buf.decode("utf-8", "replace")
if "error" in text.lower():
    sys.stderr.write(text)
    sys.exit(1)
PY
}

check_vga() {
    case "$1" in
    cirrus | cirrus-noblit | std) return 0 ;;
    *) return 1 ;;
    esac
}

vga_args() {
    case "$1" in
    cirrus) printf '%s\n' "-vga" "cirrus" ;;
    cirrus-noblit) printf '%s\n' "-device" "cirrus-vga,blitter=off" ;;
    std) printf '%s\n' "-vga" "std" ;;
    *) die "unknown vga model: $1 (use cirrus, cirrus-noblit or std)" ;;
    esac
}

type_iso() {
    local iso="$ISOS/$1.iso"
    [ -f "$iso" ] || die "missing iso: $iso (put the install CD there)"
    echo "$iso"
}

cmd_install() {
    local type="" iso="" force=0 arg boot disk bin vga_name=cirrus
    local -a accel=() cpu=() vga=()

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        --iso*) die "--iso is gone: put the CD at isos/<type>.iso" ;;
        --patch9x) die "--patch9x is only for 'vm.sh run', not for install" ;;
        --ship) die "--ship is only for 'vm.sh run', not for install" ;;
        --force) force=1 ;;
        --vga=*) vga_name=${arg#*=} ;;
        --no-kvm) NO_KVM=1 ;;
        *) die "unknown option: $arg" ;;
        esac
    done

    [ -n "$type" ] || die "missing --type"
    is_type "$type" || die "unknown type: $type"
    check_vga "$vga_name" ||
        die "unknown vga model: $vga_name (use cirrus, cirrus-noblit or std)"
    mapfile -t vga < <(vga_args "$vga_name")
    iso=$(type_iso "$type")

    boot="order=d"
    load_type "$type"
    bin=$(qemu_bin)
    command -v "$bin" >/dev/null || die "missing tool: $bin"
    command -v qemu-img >/dev/null || die "missing tool: qemu-img"

    disk="$VMS/$type/disk.qcow2"
    if [ -f "$disk" ] && [ "$force" -eq 0 ]; then
        die "disk exists: $disk (use --force to replace it)"
    fi
    rm -rf "${VMS:?}/$type"
    mkdir -p "$VMS/$type"
    qemu-img create -f qcow2 "$disk" "$DISK" >/dev/null
    echo "created $disk ($DISK)"

    if [ "$NO_KVM" -eq 0 ] && [ "$KVM_OK" -eq 1 ] && kvm_ok; then
        accel=(-enable-kvm)
    fi
    if [ -n "$CPU" ]; then
        cpu=(-cpu "$CPU")
    fi

    "$bin" "${accel[@]}" "${cpu[@]}" -M "$MACHINE" -m "$RAM" "${vga[@]}" \
        -rtc base=localtime \
        -drive "file=$disk,if=ide,format=qcow2" \
        -drive "file=$iso,media=cdrom" \
        -netdev user,id=net0 -device "$NIC,netdev=net0" \
        -audiodev none,id=snd0 -device "sb16,audiodev=snd0" \
        -monitor "unix:$(monitor_sock "$type"),server=on,wait=off" \
        -boot "$boot"
}

# One CD with both setups: the normal NSIS one as NSETUP.EXE and the small
# 386 one as SETUP.EXE, so the VM can try either.
build_installer_iso() {
    local type=$1 stage iso bin

    stage="$VMS/$type/cd"
    iso="$VMS/$type/legacyshot.iso"
    rm -rf "$stage"
    mkdir -p "$stage"
    cp "$2" "$stage/NSETUP.EXE"
    cp "$3" "$stage/SETUP.EXE"
    if command -v xorriso >/dev/null; then
        bin=xorriso
        "$bin" -as mkisofs -J -joliet-long -r -V LEGACYSHOT \
            -o "$iso" "$stage" >/dev/null
    elif command -v genisoimage >/dev/null; then
        genisoimage -J -joliet-long -r -V LEGACYSHOT -o "$iso" "$stage" >/dev/null
    else
        die "need xorriso or genisoimage"
    fi
    echo "$iso"
}

cmd_run() {
    local type="" arg bin disk installer setup386 version suffix iso patch9x=0
    local ship=0
    local boot sound_on=1 net_off=0 vga_name=cirrus
    local image
    local -a accel=() floppy=() cpu=() sound=() net=() vga=()

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        --iso*) die "--iso is gone: put the CD at isos/<type>.iso" ;;
        --patch9x) patch9x=1 ;;
        --ship) ship=1 ;;
        --sound) sound_on=1 ;;
        --no-sound) sound_on=0 ;;
        --no-net) net_off=1 ;;
        --vga=*) vga_name=${arg#*=} ;;
        --no-kvm) NO_KVM=1 ;;
        *) die "unknown option: $arg" ;;
        esac
    done

    [ -n "$type" ] || die "missing --type"
    is_type "$type" || die "unknown type: $type"

    boot="order=c"
    if [ "$patch9x" -eq 1 ]; then
        case "$type" in
        win95 | win98 | winme) ;;
        *) die "--patch9x works only for win95, win98 and winme" ;;
        esac
        image=$(find_patch_image) ||
            die "missing patcher9x.img or patcher9x.ima in isos/"
        floppy=(-drive "file=$image,if=floppy,format=raw")
        boot="order=a"
    fi

    load_type "$type"
    check_vga "$vga_name" ||
        die "unknown vga model: $vga_name (use cirrus, cirrus-noblit or std)"
    mapfile -t vga < <(vga_args "$vga_name")

    disk="$VMS/$type/disk.qcow2"
    if [ ! -f "$disk" ]; then
        die "no disk for $type (run: scripts/vm.sh install --type=$type)"
    fi

    bin=$(qemu_bin)
    command -v "$bin" >/dev/null || die "missing tool: $bin"

    if [ "$ship" -eq 1 ]; then
        version=$(cat "$ROOT/VERSION")
        if [ "$type" = "winxp64" ]; then
            suffix=x86-64
        else
            suffix=x86-32
        fi
        installer="$DIST/LegacyShot-$version-setup-$suffix.exe"
        setup386="$DIST/LegacyShot-$version-setup-386-$suffix.exe"
        if [ ! -f "$installer" ]; then
            die "installer missing: $installer (run make setup first)"
        fi
        if [ ! -f "$setup386" ]; then
            die "installer missing: $setup386 (run make setup first)"
        fi
        iso=$(build_installer_iso "$type" "$installer" "$setup386")
        echo "installer cd: $iso"
    else
        # Setup needs the CD after the first reboot. Attach it here too.
        iso=$(type_iso "$type")
        echo "setup cd: $iso"
    fi

    if [ "$NO_KVM" -eq 0 ] && [ "$KVM_OK" -eq 1 ] && kvm_ok; then
        accel=(-enable-kvm)
    fi
    if [ -n "$CPU" ]; then
        cpu=(-cpu "$CPU")
    fi
    # The sound card is on for every start, so the recorder finds a device.
    # Its emulation can hold the QEMU loop for a few seconds on Windows 98
    # and 2000, so --no-sound leaves it out.
    if [ "$sound_on" -eq 1 ]; then
        sound=(-audiodev "none,id=snd0" -device "sb16,audiodev=snd0")
    fi
    if [ "$net_off" -eq 0 ]; then
        net=(-netdev "user,id=net0" -device "$NIC,netdev=net0")
    fi
    # The monitor socket lets 'vm.sh screenshot' reach a running VM.
    rm -f "$(monitor_sock "$type")"

    "$bin" "${accel[@]}" "${cpu[@]}" -M "$MACHINE" -m "$RAM" "${vga[@]}" \
        -rtc base=localtime \
        -drive "file=$disk,if=ide,format=qcow2" \
        -drive "file=$iso,media=cdrom" \
        "${net[@]}" "${sound[@]}" \
        -monitor "unix:$(monitor_sock "$type"),server=on,wait=off" \
        -boot "$boot" "${floppy[@]}"
}

cmd_screenshot() {
    local type="" name="" arg sock out ppm

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        --name=*) name=${arg#*=} ;;
        *) die "unknown option: $arg" ;;
        esac
    done

    [ -n "$type" ] || die "missing --type"
    is_type "$type" || die "unknown type: $type"
    [ -n "$name" ] || name=$type

    command -v python3 >/dev/null || die "missing tool: python3"
    command -v convert >/dev/null || die "missing tool: convert (ImageMagick)"

    sock=$(monitor_sock "$type")
    if [ ! -S "$sock" ]; then
        die "no running VM for $type (start it with: scripts/vm.sh run --type=$type)"
    fi

    mkdir -p "$VMS"
    out="$VMS/$name.png"
    ppm="$VMS/$name.ppm"
    rm -f "$ppm"
    monitor_send "$sock" "screendump $ppm"
    [ -s "$ppm" ] || die "the VM gave no picture"
    convert "$ppm" "$out" || die "convert failed"
    rm -f "$ppm"
    echo "$out"
}

cmd_uninstall() {
    local type="" arg answer

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        *) die "unknown option: $arg" ;;
        esac
    done

    [ -n "$type" ] || die "missing --type"
    is_type "$type" || die "unknown type: $type"
    [ -d "$VMS/$type" ] || die "nothing to remove for $type"

    printf 'Delete all files of %s? Type "yes" to confirm: ' "$type"
    read -r answer
    if [ "$answer" != "yes" ]; then
        echo "cancelled"
        exit 0
    fi
    rm -rf "${VMS:?}/$type"
    echo "removed $type"
}

cmd_list() {
    local t state kvm cpu
    printf '%-8s %-7s %-5s %-5s %-9s %s\n' TYPE ARCH RAM DISK INSTALLED KVM
    for t in $TYPES; do
        load_type "$t"
        state=no
        if [ -f "$VMS/$t/disk.qcow2" ]; then
            state=yes
        fi
        kvm=no
        if [ "$KVM_OK" -eq 1 ] && kvm_ok; then
            kvm=yes
        fi
        if [ -n "$CPU" ]; then
            cpu=" cpu=$CPU"
        else
            cpu=""
        fi
        printf '%-8s %-7s %-5s %-5s %-9s %-9s %s\n' \
            "$t" "$ARCH" "$RAM" "$DISK" "$state" "$kvm" "$cpu"
    done
    if ! command -v qemu-system-i386 >/dev/null; then
        echo "note: qemu-system-i386 is not installed"
    fi
}

if [ $# -eq 0 ]; then
    usage
    exit 1
fi

cmd=$1
shift

case "$cmd" in
help | -h | --help) usage ;;
list) cmd_list ;;
install) cmd_install "$@" ;;
run) cmd_run "$@" ;;
screenshot) cmd_screenshot "$@" ;;
uninstall) cmd_uninstall "$@" ;;
*) die "unknown command: $cmd (try: scripts/vm.sh help)" ;;
esac
