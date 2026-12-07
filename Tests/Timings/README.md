# Timings host tests

Run from the repository root with Python 3 and GCC:

```sh
python3 Tests/Timings/run.py
```

The runner builds and executes every suite with `-Og` and `-Ofast`, matching the
project's Debug and Release optimization choices. Executables are created in a
temporary directory and removed afterwards; the firmware build is unchanged.
`CC` or `--cc` selects a GCC-compatible host compiler.

For a focused run:

```sh
python3 Tests/Timings/run.py --suite rundown --optimization Og
```

## Code under test

These tests compile the repository's actual `timing_base.c`, `timing_common.c`,
`timing_ignition.c`, `timing_injection.c`, `queuedpulses.c`, `time.c`, and
interpolation implementation. The public timing, sensor, and configuration
structures come from the normal headers.

The fixture replaces hardware timer programming, GPIO writes, input readings,
context lookup, PowerModing callbacks, and unrelated timing consumers. Small
include stubs avoid loading the complete ECU core and replace the ARM square-root
instruction with host `sqrtf`. A fake clock dispatches the real pulse-queue IRQ
callback at timer deadlines and records output transitions and natural pulse
completion counters. Queue reset is never treated as a natural completion.

## Coverage

- **Queue:** future and active pulses; completion during a gap; multiple outputs
  on one timer; reset preserving completion history; late keep-width pulses;
  overlapping contiguous pulses; timebase wrap; ignored short/expired pulses;
  status validation and nested interrupt masking.
- **Schedulers:** per-cylinder and per-group inhibition; an active injection or
  coil dwell finishing naturally; reopening gates; zero-fuel attempts;
  preservation of ignition acceptance and request counters; paired output
  ownership.
- **Rundown:** one final injection per physical injector output, followed by the
  next natural ignition end, with the same sequence for phased and paired modes;
  shared-output aliases; multiple ignition groups; entry during an active pulse;
  no new pulses after completion; request retention until queues finish;
  RUNDOWN to INHIBITED; cancellation and restart; engine stop with no further
  crank callbacks; transient ignition inhibition; timebase wrap; zero fuel;
  reset, disabled configuration, and reconfiguration.

These are deterministic host tests of the scheduling and shutdown logic. They do
not compile the STM32 image or measure hardware interrupt latency and electrical
output timing.
