#!/usr/bin/env python3
"""Run the timing shutdown tests against the repository's actual C sources."""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    test_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=test_dir.parents[1])
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--suite", choices=("all", "queue", "schedulers", "rundown"), default="all")
    parser.add_argument("--optimization", choices=("both", "Og", "Ofast"), default="both")
    args = parser.parse_args()
    root = args.repo.resolve()

    includes = [test_dir / "stubs"]
    includes += sorted({header.parent for directory in ("ECU", "Common", "Math", "Multicore")
                        for header in (root / directory).rglob("*.h")})
    queue_sources = [root / "ECU/Drivers/QueuedPulses/Src/queuedpulses.c",
                     root / "ECU/Drivers/Time/Src/time.c", test_dir / "hardware.c"]
    timing_sources = queue_sources + [
        root / f"ECU/Timings/{module}/Src/timing_{name}.c" for module, name in
        (("Base", "base"), ("Common", "common"), ("Ignition", "ignition"), ("Injection", "injection"))
    ] + [root / "Math/interpolation.c", root / "Math/math_misc.c", test_dir / "timings_fixture.c"]

    suites = ("queue", "schedulers", "rundown") if args.suite == "all" else (args.suite,)
    optimizations = ("Og", "Ofast") if args.optimization == "both" else (args.optimization,)
    with tempfile.TemporaryDirectory(prefix="autoecuv2-timings-tests-") as build_dir:
        for optimization in optimizations:
            for suite in suites:
                print(f"Building and running {suite} (-{optimization})", flush=True)
                target = Path(build_dir) / f"test_{suite}_{optimization}"
                command = [args.cc, "-std=gnu11", f"-{optimization}", "-g", "-Wall", "-Wextra",
                           "-Wno-sign-compare", "-Wno-unused-parameter", "-Wno-unused-function",
                           "-Wno-enum-conversion", "-DCORE_CM7", "-include", str(test_dir / "stubs/math_fast.h")]
                command += ["-I" + str(path) for path in includes]
                command += [str(source) for source in (queue_sources if suite == "queue" else timing_sources)]
                command += [str(test_dir / f"test_{suite}.c"), "-lm", "-o", str(target)]
                result = subprocess.run(command)
                if result.returncode:
                    return result.returncode
                result = subprocess.run([str(target)])
                if result.returncode:
                    return 1
    print("All selected timing tests passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
