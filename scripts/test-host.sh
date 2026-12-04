#!/usr/bin/env bash
# Load every exercise module into the kernel this script is running on.
# This can panic the machine. Prefer `make test-vm EX=...` once the guest boots.
# The stubs are safe to load; the tests fail until the TODOs are done.
#
# Usage: sudo scripts/test-host.sh [01-hello ...]

set -u

unset CDPATH
root=$(cd "$(dirname "$0")/.." && pwd)

if [ "$(id -u)" -ne 0 ]; then
	echo "kplay: test-host loads kernel modules. Re-run as root." >&2
	exit 1
fi

if [ "$#" -gt 0 ]; then
	exercises=("$@")
else
	exercises=(
		01-hello
		02-chardev
		03-proc-sysfs
		04-threads
		05-locking
		06-memory
		07-debugging
		08-capstone
	)
fi

fail=0
for ex in "${exercises[@]}"; do
	echo "======== $ex ========"
	if sh "$root/exercises/$ex/test.sh"; then
		echo "PASS $ex"
	else
		echo "FAIL $ex (expected until the TODOs in that exercise are done)"
		fail=1
	fi
done

exit "$fail"
