#!/usr/bin/env bash
# Build one exercise against the playground kernel and run its test in QEMU.
# Usage: scripts/test-in-vm.sh 01-hello

set -euo pipefail

unset CDPATH

root=$(cd "$(dirname "$0")/.." && pwd)
ex=${1:?usage: scripts/test-in-vm.sh 01-hello}

if [ ! -d "$root/exercises/$ex" ]; then
	echo "kplay: no exercise $ex" >&2
	exit 1
fi

make -C "$root/exercises/$ex"
if [ -f "$root/exercises/$ex/test_user.c" ]; then
	if ! command -v musl-gcc >/dev/null 2>&1; then
		echo "kplay: musl-gcc is required so the ioctl test runs in the initramfs." >&2
		echo "kplay: sudo apt-get install -y musl-tools" >&2
		exit 1
	fi
	make -C "$root/exercises/$ex" test_user.static
fi

mkdir -p "$root/build"
rm -f "$root/build/vm-test.status" "$root/build/vm-test.log"

set +e
KPLAY_TEST=$ex timeout --foreground "${KPLAY_TEST_TIMEOUT:-180}" \
	"$root/scripts/run-qemu.sh"
rc=$?
set -e

if [ ! -f "$root/build/vm-test.status" ]; then
	echo "kplay: guest wrote no status file (qemu exit $rc)." >&2
	echo "kplay: if the console showed a 9p or panic message, fix the kernel config and retry." >&2
	exit 1
fi

echo "----- exercises/$ex/test.sh -----"
cat "$root/build/vm-test.log" || true
status=$(tr -d '[:space:]' <"$root/build/vm-test.status")
echo "----- guest status: $status -----"
exit "$status"
