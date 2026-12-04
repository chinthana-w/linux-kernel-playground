#!/usr/bin/env bash
# Download a pinned LTS kernel, configure a small guest, and build bzImage.
# The version pin lives in kernel/VERSION. Override with KERNEL_VERSION=x.y.z.
#
#   ./scripts/build-kernel.sh
#   KPLAY_BASE=defconfig ./scripts/build-kernel.sh
#   KPLAY_KASAN=1 KPLAY_MEM=2048 ./scripts/build-kernel.sh   # then boot with that RAM
#   KPLAY_REBUILD=1 ./scripts/build-kernel.sh                # reconfigure and rebuild

set -euo pipefail

unset CDPATH
root=$(cd "$(dirname "$0")/.." && pwd)
version=${KERNEL_VERSION:-$(tr -d '[:space:]' <"$root/kernel/VERSION")}
base_url=${KERNEL_URL_BASE:-https://cdn.kernel.org/pub/linux/kernel/v6.x}
jobs=${KPLAY_JOBS:-$(nproc)}
base_config=${KPLAY_BASE:-tinyconfig}

cache=$root/build/cache
src=$root/build/linux-$version
obj=$root/build/kbuild
tarball=$cache/linux-$version.tar.xz

mkdir -p "$cache"

if [ ! -f "$tarball" ]; then
	echo "kplay: downloading linux-$version"
	curl -fL --retry 5 --retry-delay 2 -o "$tarball.partial" \
		"$base_url/linux-$version.tar.xz"
	mv "$tarball.partial" "$tarball"
fi

echo "kplay: verifying sha256"
sums=$(curl -fsSL --retry 5 --retry-delay 2 "$base_url/sha256sums.asc")
want=$(printf '%s\n' "$sums" | awk -v f="linux-$version.tar.xz" '$2 == f { print $1; exit }')
if [ -z "$want" ]; then
	echo "kplay: linux-$version.tar.xz not listed in sha256sums.asc" >&2
	exit 1
fi
echo "$want  $tarball" | sha256sum -c -

if [ ! -d "$src" ]; then
	echo "kplay: extracting"
	tar -C "$root/build" -xf "$tarball"
fi

if [ "${KPLAY_REBUILD:-0}" = 1 ] || [ ! -f "$obj/.config" ]; then
	echo "kplay: configuring ($base_config)"
	make -C "$src" O="$obj" "$base_config"
	frags=()
	if [ "$base_config" = tinyconfig ]; then
		for c in "$src/kernel/configs/kvm_guest.config" \
			"$src/arch/x86/configs/kvm_guest.config"; do
			if [ -f "$c" ]; then
				frags+=("$c")
				break
			fi
		done
	fi
	frags+=("$root/kernel/guest.fragment")
	if [ "${KPLAY_KASAN:-0}" = 1 ]; then
		frags+=("$root/kernel/kasan.fragment")
	fi
	if [ "${KPLAY_LOCKDEP:-0}" = 1 ]; then
		frags+=("$root/kernel/lockdep.fragment")
	fi
	if [ "${KPLAY_KCSAN:-0}" = 1 ]; then
		frags+=("$root/kernel/kcsan.fragment")
	fi
	"$src/scripts/kconfig/merge_config.sh" -O "$obj" -m "$obj/.config" "${frags[@]}"
	make -C "$src" O="$obj" olddefconfig

	missing=0
	for opt in CONFIG_64BIT CONFIG_9P_FS CONFIG_NET_9P_VIRTIO \
		CONFIG_SERIAL_8250_CONSOLE CONFIG_BLK_DEV_INITRD \
		CONFIG_BINFMT_SCRIPT CONFIG_MODULES CONFIG_DEVTMPFS \
		CONFIG_PRINTK CONFIG_DEBUG_FS; do
		if ! grep -q "^${opt}=y" "$obj/.config"; then
			echo "kplay: $opt is not =y after olddefconfig" >&2
			missing=1
		fi
	done
	if [ "$missing" -ne 0 ]; then
		echo "kplay: config is not bootable. Retry with KPLAY_BASE=defconfig." >&2
		exit 1
	fi
fi

if command -v ccache >/dev/null 2>&1; then
	export CC="${CC:-ccache gcc}"
	export HOSTCC="${HOSTCC:-ccache gcc}"
fi

echo "kplay: building bzImage and modules (-j$jobs)"
# `modules` produces Module.symvers. Out-of-tree modpost in 6.18 errors
# without it, even when CONFIG_MODVERSIONS is off. The tiny guest has
# almost everything built-in, so this is not a second full kernel build.
make -C "$src" O="$obj" -j"$jobs" bzImage modules
if grep -q '^CONFIG_GDB_SCRIPTS=y' "$obj/.config"; then
	make -C "$src" O="$obj" -j"$jobs" scripts_gdb || true
fi

rel=$(make -C "$obj" -s kernelrelease)
printf '%s\n' "$obj" >"$root/build/kdir"
printf '%s\n' "$rel" >"$root/build/kernelrelease"
echo "kplay: built $rel"
echo "kplay: bzImage $obj/arch/x86/boot/bzImage"
echo "kplay: module KDIR written to build/kdir"
