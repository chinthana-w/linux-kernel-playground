#!/bin/sh
# Helpers for acceptance tests. Source this from each exercise test.sh.
# A failing test means the TODO(you) sections are still open, not that the
# scaffold failed to load. Do not "fix" a test to make it pass.

kplay_fail() {
	echo "FAIL: $*" >&2
	exit 1
}

kplay_ok() {
	echo "ok: $*"
}

kplay_need_root() {
	if [ "$(id -u)" -ne 0 ]; then
		kplay_fail "run as root (sudo sh $0, make test-host, or make test-vm)"
	fi
}

kplay_insmod() {
	mod=$1
	shift
	base=$(basename "$mod" .ko)
	if [ ! -f "$mod" ]; then
		kplay_fail "missing $mod (from the repo: make -C $(dirname "$mod"))"
	fi
	rmmod "$base" 2>/dev/null || true
	if ! insmod "$mod" "$@"; then
		dmesg | tail -n 40 >&2 || true
		kplay_fail "insmod $base"
	fi
}

kplay_wait_path() {
	path=$1
	i=0
	while [ ! -e "$path" ]; do
		i=$((i + 1))
		if [ "$i" -gt 5 ]; then
			kplay_fail "missing $path"
		fi
		sleep 1
	done
}

# Run a command, bounding it when timeout(1) exists (a deadlocked lab).
kplay_run() {
	if command -v timeout >/dev/null 2>&1; then
		timeout 20 "$@"
	else
		"$@"
	fi
}

# grep -c exits 1 when the count is zero. Keep that from aborting set -e.
kplay_dmesg_count() {
	dmesg | grep -c -F "$1" || true
}
