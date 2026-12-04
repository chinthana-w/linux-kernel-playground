#!/usr/bin/env bash
# Boot the playground kernel. The repo is shared over virtio-9p at /mnt/host.
#
#   ./scripts/run-qemu.sh
#   KPLAY_GDB=1 ./scripts/run-qemu.sh          # -s -S, gdb on :1234
#   KPLAY_TEST=01-hello ./scripts/run-qemu.sh  # init runs that exercise test
#   KPLAY_MEM=2048 ./scripts/run-qemu.sh       # use with a KASAN kernel
#
# Extra arguments are appended to the QEMU command.

set -euo pipefail

unset CDPATH
root=$(cd "$(dirname "$0")/.." && pwd)

if [ ! -f "$root/build/kdir" ]; then
	echo "kplay: no build/kdir. Run 'make kernel' first." >&2
	exit 1
fi
kdir=$(cat "$root/build/kdir")
bz=$kdir/arch/x86/boot/bzImage
initrd=$root/build/initramfs.cpio.gz

if [ ! -f "$bz" ]; then
	echo "kplay: missing $bz. Run 'make kernel'." >&2
	exit 1
fi
if [ ! -f "$initrd" ]; then
	echo "kplay: missing $initrd. Run 'make rootfs'." >&2
	exit 1
fi

mem=${KPLAY_MEM:-512}
smp=${KPLAY_SMP:-2}
append="console=ttyS0,115200 earlyprintk=serial,ttyS0,115200 nokaslr loglevel=7"

if [ -n "${KPLAY_TEST:-}" ]; then
	append="$append kplay_test=${KPLAY_TEST} panic=1"
fi
if [ -n "${KPLAY_APPEND:-}" ]; then
	append="$append ${KPLAY_APPEND}"
fi

# Commas belong to QEMU's fsdev syntax, not to the array.
# shellcheck disable=SC2054
args=(
	-m "$mem"
	-smp "$smp"
	-nographic
	-kernel "$bz"
	-initrd "$initrd"
	-append "$append"
	-fsdev "local,id=host0,path=${root},security_model=mapped-file"
	-device virtio-9p-pci,fsdev=host0,mount_tag=hostshare
)

if [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
	args+=(-enable-kvm -cpu host)
else
	echo "kplay: /dev/kvm is not usable, booting with TCG" >&2
	args+=(-cpu qemu64)
fi

if [ "${KPLAY_GDB:-0}" = 1 ]; then
	args+=(-s -S)
	echo "kplay: QEMU is waiting. In another shell:" >&2
	echo "  gdb -q $kdir/vmlinux -ex 'target remote :1234'" >&2
fi

if [ -n "${KPLAY_TEST:-}" ]; then
	# Guest reboot ends the process so the test runner can collect a status file.
	args+=(-no-reboot)
fi

exec qemu-system-x86_64 "${args[@]}" "$@"
