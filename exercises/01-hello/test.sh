#!/bin/sh
# Acceptance test for exercise 01. Fails until the TODOs are implemented.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
# shellcheck disable=SC1091
. "$HERE/../test-lib.sh"

kplay_need_root
cleanup() { rmmod hello_kplay 2>/dev/null || true; }
trap cleanup EXIT

token=kplaytok$$
kplay_insmod "$HERE/hello_kplay.ko" greeting="$token" repeat=2

n=$(kplay_dmesg_count "kplay: hello, $token")
if [ "$n" -ne 2 ]; then
	kplay_fail "expected 2 lines 'kplay: hello, $token', found $n"
fi
kplay_ok "greeting repeated twice"

before=$(kplay_dmesg_count "kplay: goodbye")
rmmod hello_kplay
after=$(kplay_dmesg_count "kplay: goodbye")
if [ "$after" -le "$before" ]; then
	kplay_fail "missing 'kplay: goodbye' on rmmod"
fi
kplay_ok "goodbye"

before=$(kplay_dmesg_count "kplay: repeat out of range")
if insmod "$HERE/hello_kplay.ko" repeat=0; then
	kplay_fail "repeat=0 was accepted"
fi
if insmod "$HERE/hello_kplay.ko" repeat=11; then
	kplay_fail "repeat=11 was accepted"
fi
after=$(kplay_dmesg_count "kplay: repeat out of range")
if [ "$after" -lt $((before + 2)) ]; then
	kplay_fail "missing 'kplay: repeat out of range'"
fi
kplay_ok "out-of-range repeat rejected"

echo "PASS 01-hello"
