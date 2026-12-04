#!/bin/sh
# Print a kernel build directory suitable for `make -C "$kdir" M=... modules`.
# Order: $KDIR, repo build/kdir (playground kernel), running kernel, any
# installed linux-headers-*-generic tree.

set -eu

unset CDPATH

root=$(cd "$(dirname "$0")/.." && pwd)

if [ -n "${KDIR:-}" ] && [ -d "$KDIR" ]; then
	printf '%s\n' "$KDIR"
	exit 0
fi

if [ -f "$root/build/kdir" ]; then
	kdir=$(cat "$root/build/kdir")
	if [ -d "$kdir" ]; then
		printf '%s\n' "$kdir"
		exit 0
	fi
	echo "find-kdir: ignoring stale build/kdir ($kdir)" >&2
fi

running="/lib/modules/$(uname -r)/build"
if [ -d "$running" ]; then
	printf '%s\n' "$running"
	exit 0
fi

found=$(find /usr/src -maxdepth 1 -type d -name 'linux-headers-*-generic' 2>/dev/null | sort -V | tail -n 1 || true)
if [ -n "$found" ]; then
	ver=$(basename "$found" | sed 's/^linux-headers-//')
	if [ -d "/lib/modules/$ver/build" ]; then
		printf '%s\n' "/lib/modules/$ver/build"
	else
		printf '%s\n' "$found"
	fi
	exit 0
fi

echo "find-kdir: no kernel headers. Install linux-headers or run 'make kernel'." >&2
exit 1
