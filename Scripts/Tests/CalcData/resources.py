"""Report CalcData static memory and compiler stack frames from a CM7 build."""

import argparse
from pathlib import Path
import re
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("build", type=Path, help="Directory containing GCC .su reports")
    parser.add_argument("--readelf", default="arm-none-eabi-readelf")
    args = parser.parse_args()
    symbols = subprocess.check_output([args.readelf, "-sW", args.elf], text=True)
    pools = {"scheduler", "workspace", "bindings", "axes", "map_data", "table_sizes"}
    for line in symbols.splitlines():
        fields = line.split()
        if len(fields) != 8 or fields[3] != "OBJECT" or fields[-1] not in pools:
            continue
        address = int(fields[1], 16)
        size = int(fields[2], 0)
        if not 0x24000000 <= address < address + size <= 0x24080000:
            raise SystemExit(f"{fields[-1]} outside AXI SRAM")
        print(f"{fields[-1]:16} {size:6} bytes at {address:#x}")
        pools.remove(fields[-1])
    if pools:
        raise SystemExit(f"Missing pools in ELF: {sorted(pools)}")
    frames = []
    for report in args.build.rglob("*.su"):
        for line in report.read_text().splitlines():
            if re.search(r"calcdata_?\w*\.c:", line, re.I):
                function, size, kind = line.split("\t")
                frames.append((int(size), function, kind))
    if not frames:
        raise SystemExit("Missing CalcData -fstack-usage reports")
    size, function, kind = max(frames)
    print(f"Largest single frame: {size} bytes, {kind}, {function}")


if __name__ == "__main__":
    main()
