#!/bin/bash
set -eu
cd "$(dirname "$0")/../../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
test_dir=Scripts/Tests/CalcData
mapfile -t includes < <(sed -n 's|.*value="\.\./\.\./\([^"]*\)".*|-I\1|p;s|.*value="\.\./\([^"]*\)".*|-ICM7/\1|p' CM7/.cproject | sort -u)
sed 's/  __ASM("VSQRT.*/  retval = __builtin_sqrtf(number);/' Math/math_fast.h > "$tmp/math_fast.h"
printf '#include "common.h"\n#undef BREAKPOINT\n#define BREAKPOINT(x) __builtin_trap()\n' > "$tmp/host.h"
gcc -Werror=declaration-after-statement -fshort-enums -DCORE_CM7 -DSTM32H745xx -DUSE_HAL_DRIVER -DDEBUG -I"$tmp" "${includes[@]}" \
  -include "$tmp/host.h" -include "$tmp/math_fast.h" -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
  -ffunction-sections -fdata-sections -Wl,--gc-sections -O1 -g -fsanitize=address,undefined -no-pie \
  "$test_dir"/trace.c ECU/Core/CalcData/Core/Src/calcdata_{plan,tables,node,scheduler,resolver,virtual,flags,banked}.c ECU/Core/CalcData/{Inputs,Outputs}/Src/*.c \
  ECU/Config/Calibration/CalcData/Src/*.c ECU/Config/Calibration/Misc/Src/config_{tables,cylinders,io}.c \
  Math/{interpolation,math_misc,pid}.c -lm -o "$tmp/trace"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$tmp/trace" previous > "$tmp/previous.csv"
diff -u "$test_dir/master.csv" "$tmp/previous.csv"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$tmp/trace" previous commands > "$tmp/commands.csv"
diff -u "$test_dir/master_commands.csv" "$tmp/commands.csv"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$tmp/trace" > "$tmp/current.csv"
diff -u "$test_dir/current.csv" "$tmp/current.csv"
cat "$tmp/current.csv"
