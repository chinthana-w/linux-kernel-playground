#!/usr/bin/env bash
# Report which host tools the playground needs. Exit 1 if module builds
# cannot work. QEMU tools are reported separately because reading the labs
# and compiling against installed headers does not require them.

set -euo pipefail

missing=0

need() {
	local cmd=$1
	local why=$2
	if command -v "$cmd" >/dev/null 2>&1; then
		printf 'ok    %-18s %s\n' "$cmd" "$why"
	else
		printf 'MISS  %-18s %s\n' "$cmd" "$why"
		missing=1
	fi
}

opt() {
	local cmd=$1
	local why=$2
	if command -v "$cmd" >/dev/null 2>&1; then
		printf 'ok    %-18s %s\n' "$cmd" "$why"
	else
		printf 'opt   %-18s %s\n' "$cmd" "$why"
	fi
}

echo "Required to compile modules and the guest kernel:"
need gcc "C compiler"
need make "kbuild"
need flex "kernel lexer"
need bison "kernel parser"
need bc "kernel scripts"
need perl "kernel scripts and checkpatch"
need python3 "kernel scripts"
need git "kernel workflow later"
need curl "download the kernel tarball"
need xz "extract the kernel tarball (tar -J / xz)"
need gzip "initramfs"
need cpio "initramfs"

echo
echo "Required to boot the guest:"
need qemu-system-x86_64 "VM"
busybox_is_static() {
	local out
	out=$(ldd "$1" 2>&1 || true)
	case "$out" in
	*"not a dynamic executable"*) return 0 ;;
	esac
	return 1
}
if command -v busybox >/dev/null 2>&1 && busybox_is_static "$(command -v busybox)"; then
	printf 'ok    %-18s %s\n' "busybox" "static ($(command -v busybox))"
else
	printf 'MISS  %-18s %s\n' "busybox-static" "install the busybox-static package"
	missing=1
fi

echo
echo "Optional:"
opt musl-gcc "static userspace tests inside the guest"
opt gdb "exercise 07, attach to QEMU"
opt pahole "only if you enable CONFIG_DEBUG_INFO_BTF"
opt ccache "faster kernel rebuilds"
opt sparse "semantic checker, make C=1"

unset CDPATH
root=$(cd "$(dirname "$0")/.." && pwd)
echo
if "$root/scripts/find-kdir.sh" >/dev/null 2>&1; then
	echo "kernel headers: $("$root/scripts/find-kdir.sh")"
else
	echo "kernel headers: none yet (make check-skeleton will fail until headers exist or you 'make kernel')"
fi

if [ "$missing" -ne 0 ]; then
	echo
	echo "Install the missing packages. On Ubuntu 24.04:"
	echo "  sudo apt-get install -y build-essential flex bison bc libssl-dev libelf-dev \\"
	echo "    libncurses-dev qemu-system-x86 busybox-static cpio gzip xz-utils curl \\"
	echo "    ca-certificates git python3 perl kmod gdb musl-tools"
	exit 1
fi
