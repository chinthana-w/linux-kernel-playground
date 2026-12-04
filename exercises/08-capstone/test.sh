#!/bin/sh
# Acceptance test for exercise 08. Fails until the TODOs are implemented.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

SYS=/sys/kernel/kplay_vtemp

kplay_need_root
cleanup() { rmmod vtemp_kplay 2>/dev/null || true; }
trap cleanup EXIT

kplay_insmod "$HERE/vtemp_kplay.ko"
kplay_wait_path "$SYS/enable"
kplay_wait_path /sys/class/misc/kplay_vtemp/dev
if [ ! -c /dev/kplay_vtemp ]; then
	majmin=$(cat /sys/class/misc/kplay_vtemp/dev)
	mknod /dev/kplay_vtemp c "${majmin%:*}" "${majmin#*:}"
fi

if ! printf '%s\n' 200 > "$SYS/sampling_ms"; then
	kplay_fail "sampling_ms store failed"
fi
if ! kplay_run sh -c "printf '%s\n' 1 > $SYS/enable"; then
	kplay_fail "enable failed"
fi

gen=0
i=0
while [ "$i" -lt 40 ]; do
	gen=$(cat "$SYS/generation")
	if [ "$gen" -ge 2 ]; then
		break
	fi
	i=$((i + 1))
	sleep 0.1 2>/dev/null || sleep 1
done
if [ "$gen" -lt 2 ]; then
	kplay_fail "generation did not advance (got $gen)"
fi
kplay_ok "sampler is running (generation $gen)"

temp=$((20000 + gen % 1000))
if ! grep -qx "gen=${gen} temp_mC=${temp}" /proc/kplay_vtemp; then
	kplay_fail "proc history missing 'gen=${gen} temp_mC=${temp}'"
fi
kplay_ok "proc history"

if [ -x "$HERE/test_user.static" ]; then
	user=$HERE/test_user.static
elif [ -x "$HERE/test_user" ]; then
	user=$HERE/test_user
else
	kplay_fail "build test_user (make -C exercises/08-capstone test_user)"
fi
"$user"

echo "PASS 08-capstone"
