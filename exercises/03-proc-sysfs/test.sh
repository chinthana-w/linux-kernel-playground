#!/bin/sh
# Acceptance test for exercise 03. Fails until the TODOs are implemented.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

kplay_need_root
cleanup() { rmmod proc_kplay 2>/dev/null || true; }
trap cleanup EXIT

kplay_insmod "$HERE/proc_kplay.ko"
kplay_wait_path /sys/kernel/kplay/note
kplay_wait_path /proc/kplay_status

if ! kplay_run sh -c 'printf "%s\n" ready > /sys/kernel/kplay/note'; then
	kplay_fail "writing the note failed"
fi
if ! kplay_run sh -c 'printf "%s\n" 1 > /sys/kernel/kplay/enable'; then
	kplay_fail "writing enable failed"
fi

note=$(cat /sys/kernel/kplay/note)
enable=$(cat /sys/kernel/kplay/enable)
status=$(cat /proc/kplay_status)
expect="enable: 1
note: ready"

if [ "$note" != "ready" ]; then
	kplay_fail "note is '$note', expected ready"
fi
kplay_ok "sysfs note"
if [ "$enable" != "1" ]; then
	kplay_fail "enable is '$enable', expected 1"
fi
kplay_ok "sysfs enable"
if [ "$status" != "$expect" ]; then
	kplay_fail "proc status is '$status'"
fi
kplay_ok "proc status"

if printf '%s\n' 2 > /sys/kernel/kplay/enable 2>/dev/null; then
	kplay_fail "enable=2 was accepted"
fi
kplay_ok "enable rejects 2"

echo "PASS 03-proc-sysfs"
