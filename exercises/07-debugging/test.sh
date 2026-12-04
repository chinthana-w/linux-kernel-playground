#!/bin/sh
# Acceptance test for the dynamic-debug half of exercise 07.
# The oops, ftrace, KASAN, lockdep, and gdb sections are manual. See README.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

kplay_need_root
cleanup() { rmmod dbg_kplay 2>/dev/null || true; }
trap cleanup EXIT

kplay_insmod "$HERE/dbg_kplay.ko"

if [ ! -d /sys/kernel/debug ]; then
	mkdir -p /sys/kernel/debug
fi
if [ ! -e /sys/kernel/debug/dynamic_debug/control ]; then
	mount -t debugfs none /sys/kernel/debug 2>/dev/null || true
fi
if [ ! -e /sys/kernel/debug/dynamic_debug/control ]; then
	kplay_fail "dynamic_debug control file missing (CONFIG_DYNAMIC_DEBUG)"
fi
kplay_wait_path /sys/kernel/debug/kplay_dbg/trigger

if ! printf '%s\n' 'module dbg_kplay +p' > /sys/kernel/debug/dynamic_debug/control; then
	kplay_fail "could not enable dynamic debug"
fi

before=$(kplay_dmesg_count "kplay_dbg: event id=1")
if ! printf '%s\n' ping > /sys/kernel/debug/kplay_dbg/trigger; then
	kplay_fail "ping trigger failed"
fi
after=$(kplay_dmesg_count "kplay_dbg: event id=1")
if [ "$after" -le "$before" ]; then
	kplay_fail "pr_debug line 'kplay_dbg: event id=1' did not appear"
fi
kplay_ok "dynamic debug ping"

echo "PASS 07-debugging (automated portion)"
