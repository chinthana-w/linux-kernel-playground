#!/bin/sh
# Acceptance test for exercise 06. Fails until the TODOs are implemented.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

kplay_need_root
cleanup() { rmmod mem_kplay 2>/dev/null || true; }
trap cleanup EXIT

kplay_insmod "$HERE/mem_kplay.ko"
kplay_wait_path /sys/class/misc/kplay_mem/dev
if [ ! -c /dev/kplay_mem ]; then
	majmin=$(cat /sys/class/misc/kplay_mem/dev)
	mknod /dev/kplay_mem c "${majmin%:*}" "${majmin#*:}"
fi

if [ -x "$HERE/test_user.static" ]; then
	user=$HERE/test_user.static
elif [ -x "$HERE/test_user" ]; then
	user=$HERE/test_user
else
	kplay_fail "build test_user (make -C exercises/06-memory test_user)"
fi

"$user"
echo "PASS 06-memory"
