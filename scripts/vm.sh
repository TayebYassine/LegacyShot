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
  scripts/vm.sh install --type=<t> [--force] [--no-kvm]
  scripts/vm.sh run --type=<t> [--patch9x] [--ship] [--no-kvm]
  scripts/vm.sh uninstall --type=<t>

types: win95 win98 winme winnt4 win2k winxp32 winxp64

Windows ISO: isos/<type>.iso (example: --type=win98 uses isos/win98.iso)
--patch9x  run only: attach patcher9x.img or patcher9x.ima from isos/
           and boot it (win95, win98 and winme only)
--ship     run only: attach the LegacyShot installer CD from dist/
           instead of the Windows ISO
--force    replace an existing disk on install
--no-kvm   use pure software emulation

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

type_iso() {
    local iso="$ISOS/$1.iso"
    [ -f "$iso" ] || die "missing iso: $iso (put the install CD there)"
    echo "$iso"
}

cmd_install() {
    local type="" iso="" force=0 arg boot disk bin
    local -a accel=() cpu=()

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        --iso*) die "--iso is gone: put the CD at isos/<type>.iso" ;;
        --patch9x) die "--patch9x is only for 'vm.sh run', not for install" ;;
        --ship) die "--ship is only for 'vm.sh run', not for install" ;;
        --force) force=1 ;;
        --no-kvm) NO_KVM=1 ;;
        *) die "unknown option: $arg" ;;
        esac
    done

    [ -n "$type" ] || die "missing --type"
    is_type "$type" || die "unknown type: $type"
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

    "$bin" "${accel[@]}" "${cpu[@]}" -M "$MACHINE" -m "$RAM" -vga cirrus \
        -rtc base=localtime \
        -drive "file=$disk,if=ide,format=qcow2" \
        -drive "file=$iso,media=cdrom" \
        -netdev user,id=net0 -device "$NIC,netdev=net0" \
        -audiodev none,id=snd0 -device "sb16,audiodev=snd0" \
        -boot "$boot"
}

build_installer_iso() {
    local type=$1 stage iso bin

    stage="$VMS/$type/cd"
    iso="$VMS/$type/legacyshot.iso"
    rm -rf "$stage"
    mkdir -p "$stage"
    cp "$2" "$stage/LEGACYSHOT.EXE"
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
    local type="" arg bin disk installer version suffix iso patch9x=0 ship=0 boot
    local image
    local -a accel=() floppy=() cpu=()

    for arg in "$@"; do
        case "$arg" in
        --type=*) type=${arg#*=} ;;
        --iso*) die "--iso is gone: put the CD at isos/<type>.iso" ;;
        --patch9x) patch9x=1 ;;
        --ship) ship=1 ;;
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
        if [ ! -f "$installer" ]; then
            die "installer missing: $installer (run scripts/ship.sh first)"
        fi
        iso=$(build_installer_iso "$type" "$installer")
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

    "$bin" "${accel[@]}" "${cpu[@]}" -M "$MACHINE" -m "$RAM" -vga cirrus \
        -rtc base=localtime \
        -drive "file=$disk,if=ide,format=qcow2" \
        -drive "file=$iso,media=cdrom" \
        -netdev user,id=net0 -device "$NIC,netdev=net0" \
        -audiodev none,id=snd0 -device "sb16,audiodev=snd0" \
        -boot "$boot" "${floppy[@]}"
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
uninstall) cmd_uninstall "$@" ;;
*) die "unknown command: $cmd (try: scripts/vm.sh help)" ;;
esac
