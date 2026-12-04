#!/usr/bin/env bash
# Build build/initramfs.cpio.gz from a static busybox plus kernel/initramfs/init.
# Files in build/rootfs-extra/ are copied into the image if that directory exists
# (optional way to bake a .ko in when 9p is unavailable).

set -euo pipefail

unset CDPATH

root=$(cd "$(dirname "$0")/.." && pwd)
stage=$root/build/rootfs
image=$root/build/initramfs.cpio.gz

# ldd exits 1 for a static binary. Do not combine that with pipefail.
is_static() {
	local out
	out=$(ldd "$1" 2>&1 || true)
	case "$out" in
	*"not a dynamic executable"*) return 0 ;;
	esac
	return 1
}

pick_busybox() {
	local candidate
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		candidate=$BUSYBOX_BIN
		if is_static "$candidate"; then
			printf '%s\n' "$candidate"
			return 0
		fi
		echo "kplay: BUSYBOX_BIN is not a static binary: $candidate" >&2
		return 1
	fi
	for candidate in /bin/busybox /usr/bin/busybox; do
		if [ -x "$candidate" ] && is_static "$candidate"; then
			printf '%s\n' "$candidate"
			return 0
		fi
	done
	echo "kplay: no static busybox. Install busybox-static or set BUSYBOX_BIN." >&2
	return 1
}

busy=$(pick_busybox)
rm -rf "$stage"
mkdir -p "$stage"/{bin,sbin,proc,sys,dev,mnt/host,tmp,root,etc}

cp "$busy" "$stage/bin/busybox"
# Relative links. `busybox --install` records the absolute host path, which
# does not exist inside the guest.
while IFS= read -r app; do
	if [ "$app" = busybox ]; then
		continue
	fi
	ln -s busybox "$stage/bin/$app"
done < <("$stage/bin/busybox" --list)

cp "$root/kernel/initramfs/init" "$stage/init"
chmod 755 "$stage/init"

if [ -d "$root/build/rootfs-extra" ]; then
	cp -a "$root/build/rootfs-extra/." "$stage/"
fi

mkdir -p "$root/build"
# newc cpio, including /dev/console without CAP_MKNOD. See pack-initramfs.py.
python3 "$root/scripts/pack-initramfs.py" "$stage" | gzip -9 >"$image"

echo "kplay: wrote $image"
