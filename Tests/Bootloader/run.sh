#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
testdir="$root/Tests/Bootloader"
output=$(mktemp)
trap 'rm -f "$output"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -DBOOTLOADER \
    -I"$testdir/stubs" \
    -I"$root/ECU/Communication/UDS/Inc" \
    -I"$root/ECU/Common/Inc" \
    -I"$root/Common/Inc" \
    "$root/ECU/Communication/UDS/Src/uds_programming.c" \
    "$testdir/test_uds_programming.c" -o "$output"
"$output"
