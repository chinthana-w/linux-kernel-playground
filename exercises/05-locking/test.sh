#!/bin/sh
# Acceptance test for exercise 05. Fails until the TODOs are implemented.
# The racy mode is intentionally not checked: a lost update is not a stable
# oracle. Run it by hand (see the exercise README).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

SYS=/sys/kernel/kplay_lock

kplay_need_root
cleanup() { rmmod lock_kplay 2>/dev/null || true; }
trap cleanup EXIT

read_counters() {
	shared=0
	atomic=0
	while read -r key val; do
		case "$key" in
		shared:) shared=$val ;;
		atomic:) atomic=$val ;;
		esac
	done < /proc/kplay_lock
}

kplay_insmod "$HERE/lock_kplay.ko"
kplay_wait_path "$SYS/run"

if ! printf '%s\n' 100 > "$SYS/iterations"; then
	kplay_fail "could not set iterations"
fi

if ! kplay_run sh -c "printf '%s\n' locked > $SYS/run"; then
	kplay_fail "locked run failed"
fi
read_counters
if [ "$shared" -ne 400 ]; then
	kplay_fail "locked shared counter is $shared, expected 400"
fi
kplay_ok "mutex counter"

if ! kplay_run sh -c "printf '%s\n' atomic > $SYS/run"; then
	kplay_fail "atomic run failed"
fi
read_counters
if [ "$atomic" -ne 400 ]; then
	kplay_fail "atomic counter is $atomic, expected 400"
fi
kplay_ok "atomic counter"

if ! printf '%s\n' alpha > "$SYS/rcu_add"; then
	kplay_fail "rcu add alpha failed"
fi
if ! printf '%s\n' beta > "$SYS/rcu_add"; then
	kplay_fail "rcu add beta failed"
fi
if printf '%s\n' alpha > "$SYS/rcu_add" 2>/dev/null; then
	kplay_fail "duplicate rcu add was accepted"
fi
if ! grep -qx alpha /proc/kplay_rcu; then
	kplay_fail "proc list missing alpha"
fi
if ! grep -qx beta /proc/kplay_rcu; then
	kplay_fail "proc list missing beta"
fi
kplay_ok "rcu add"
if ! printf '%s\n' alpha > "$SYS/rcu_del"; then
	kplay_fail "rcu del alpha failed"
fi
if grep -qx alpha /proc/kplay_rcu; then
	kplay_fail "alpha still listed after delete"
fi
if ! grep -qx beta /proc/kplay_rcu; then
	kplay_fail "beta disappeared with alpha"
fi
if ! printf '%s\n' beta > "$SYS/rcu_del"; then
	kplay_fail "rcu del beta failed"
fi
if grep -qx beta /proc/kplay_rcu; then
	kplay_fail "beta still listed"
fi
kplay_ok "rcu delete"

echo "PASS 05-locking"
