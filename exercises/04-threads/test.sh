#!/bin/sh
# Acceptance test for exercise 04. Fails until the TODOs are implemented.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

SYS=/sys/kernel/kplay_sched
PROC=/proc/kplay_counter

kplay_need_root
cleanup() { rmmod thread_kplay 2>/dev/null || true; }
trap cleanup EXIT

counter() {
	cat "$PROC"
}

# Wait until the counter is strictly greater than $1. Prints the new value.
poll_above() {
	prev=$1
	i=0
	val=$prev
	while [ "$i" -lt 30 ]; do
		val=$(counter)
		if [ "$val" -gt "$prev" ]; then
			echo "$val"
			return 0
		fi
		i=$((i + 1))
		sleep 0.1 2>/dev/null || sleep 1
	done
	echo "$val"
	return 1
}

kplay_insmod "$HERE/thread_kplay.ko"
kplay_wait_path "$SYS/step"

before=$(counter)
if ! kplay_run sh -c "printf x > $SYS/step"; then
	kplay_fail "step write failed"
fi
after=$(counter)
if [ "$after" -le "$before" ]; then
	kplay_fail "step did not increment the counter ($before -> $after)"
fi
kplay_ok "step calls kplay_tick_once"

before=$after
if ! kplay_run sh -c "printf x > $SYS/kick"; then
	kplay_fail "kick write failed"
fi
after=$(counter)
if [ "$after" -le "$before" ]; then
	kplay_fail "workqueue kick did not increment ($before -> $after)"
fi
kplay_ok "workqueue"

if ! kplay_run sh -c "printf x > $SYS/arm"; then
	kplay_fail "arm failed (timer not armed)"
fi
if ! after=$(poll_above "$after"); then
	kplay_fail "timer did not fire"
fi
kplay_ok "timer fired once"
first=$after
sleep 1
second=$(counter)
if [ "$second" -le "$first" ]; then
	kplay_fail "timer did not re-arm ($first -> $second)"
fi
kplay_ok "timer re-armed"
if ! kplay_run sh -c "printf x > $SYS/stop"; then
	kplay_fail "stop failed"
fi

before=$(counter)
if ! kplay_run sh -c "printf x > $SYS/start"; then
	kplay_fail "start failed (kthread not running)"
fi
if ! after=$(poll_above "$before"); then
	kplay_fail "kthread did not increment"
fi
kplay_ok "kthread started"
first=$after
sleep 1
second=$(counter)
if [ "$second" -le "$first" ]; then
	kplay_fail "kthread did not loop ($first -> $second)"
fi
kplay_ok "kthread loop"

echo "PASS 04-threads"
