#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
mapfile -t includes < <(sed -n 's|.*value="\.\./\.\./\([^"]*\)".*|-I\1|p;s|.*value="\.\./\([^"]*\)".*|-ICM7/\1|p' CM7/.cproject | sort -u)
gcc -DCORE_CM7 -DSTM32H745xx -DUSE_HAL_DRIVER -DDEBUG "${includes[@]}" \
    -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -ffunction-sections -fdata-sections \
    -Wl,--gc-sections -O1 -g -fsanitize=undefined,address -no-pie \
    Scripts/Tests/test_calcdata_graph.c ECU/Core/CalcData/Core/Src/calcdata_{graph,proc,virtual}.c Math/interpolation.c -lm \
    ECU/Config/Calibration/CalcData/Src/*.c -o "$binary"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$binary"
