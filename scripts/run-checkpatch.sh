#!/usr/bin/env bash
# Run scripts/checkpatch.pl on the exercise sources.
# Uses the built kernel tree when build/kdir exists, otherwise downloads the
# pinned version's checkpatch.pl into build/checkpatch/.
# Exit status is checkpatch's (non-zero when it complains). CI treats that as
# informational.

set -euo pipefail

unset CDPATH
root=$(cd "$(dirname "$0")/.." && pwd)
version=$(tr -d '[:space:]' <"$root/kernel/VERSION")

if [ -n "${CHECKPATCH:-}" ]; then
	cp_script=$CHECKPATCH
elif [ -f "$root/build/kdir" ]; then
	kdir=$(cat "$root/build/kdir")
	if [ -f "$kdir/source/scripts/checkpatch.pl" ]; then
		cp_script=$kdir/source/scripts/checkpatch.pl
	elif [ -f "$kdir/scripts/checkpatch.pl" ]; then
		cp_script=$kdir/scripts/checkpatch.pl
	fi
fi

if [ -z "${cp_script:-}" ] || [ ! -f "$cp_script" ]; then
	dest=$root/build/checkpatch/scripts
	mkdir -p "$dest"
	base="https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/plain"
	for f in scripts/checkpatch.pl scripts/spelling.txt scripts/const_structs.checkpatch; do
		out=$dest/$(basename "$f")
		if [ ! -f "$out" ]; then
			curl -fsSL "$base/$f?h=v$version" -o "$out"
		fi
	done
	cp_script=$dest/checkpatch.pl
fi

rc=0
# Skip generated modpost sources (*.mod.c).
files=$(find "$root/exercises" -type f \( -name '*.c' -o -name '*.h' \) ! -name '*.mod.c' | sort)
for f in $files; do
	echo "== $f"
	if ! perl "$cp_script" --no-tree --show-types --terse --file "$f"; then
		rc=1
	fi
done

exit "$rc"
