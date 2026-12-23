# CalcData regression checks

Run `Scripts/Tests/CalcData/run.sh` from the repository root with Bash, GNU sed and GCC. It builds the firmware algorithms for the host with short enums, ASan and UBSan. The host substitutes a clock, peripheral samples, Config Common storage, PowerModing and the ARM square root instruction. It exercises the execution plan directly. Hardware acquisition, IPC, interrupts and physical actuator writes require a target test.

## Reference runs

The reference is master at `4f7972a362f2f270e5c9c4fc04aabfcb37997a4a`. The first commit contains the original stage runner. Both runners use fresh state for each bank count and seven 10 ms samples. Comparison is exact at five printed decimal places.

- `master.csv` covers engine runup, manifold temperature, bank charge, global airflow, injection mass and validity.
- `master_commands.csv` adds first-bank ignition, injection and knock window commands, channel zero ETC and Stepper positions and idle flags. These are INTERNAL commands before WRITE virtualization.
- `current.csv` records the planned timing of the temperature correction. With PREVIOUS on the IAT Direct Influence input both master files match. With CURRENT, the second sample uses the new manifold temperature and charge changes from 121.90376 to 116.89409 mg per cylinder cycle. The difference propagates to airflow, feedback and fuel. The alpha model retains PREVIOUS for charge or bank airflow.

The tests cover one execution per registered step, sibling ID collisions, child ID reuse under different parents, layout aliases, duplicate producers, missing inputs, graph and hierarchy cycles, reversed roots, step, input and PREVIOUS capacity, cold and invalid previous values, IO defaults, MAP to TPS fallback, external/diagnostic/simulated overrides, 8/16/32-point tables, both idle regulators and sparse maps. ECT MAXIMAL retains the existing lower reading for 82 and 96 degrees. IAT uses the first assigned slot and retains its measured temperature separately from trust. The configured air models are MAP and TPS. A dedicated direct MAF charge model is unsupported and rejected during configuration.

## Integration

Stop the slow loop before changing IO, bank layout, algorithm selection or axes. Rebuild via `calcdata_plan_configure` and resume only on success. Failure leaves the plan unavailable. Call `calcdata_plan_get(&plan)` and inspect `plan->diagnostic` and `plan->registry.parent` for the failing instance and hierarchy. Cycle entries follow dependencies from consumer to producer. PID state, IAT filters, injection counters and previous values reset on rebuild. Calibration uses the existing V1 structure with a changed binary layout. Load the new defaults before using stored calibrations.

Map 0 is the base. Up to three additional maps each accept sixteen data replacements. Populate `maps_count`, `maps[].count` and `maps[].overrides` before configuration. Request a prepared map through `core_calcdata_map_request`. The last accepted request takes effect at the next plan boundary. Axes stay fixed. No alternate map or external switching input is enabled by default.

## Build measurements

GNU Arm Embedded GCC 14.2.1, Cortex-M7, Thumb, FPv5-D16 hard float, -O2, function/data sections, section GC, newlib-nano, CM7 flash linker script. Both builds use the same flags. See the two memory reports. CM4 Config Common compiled for Cortex-M4 FPv4-SP-D16 with 1057 bytes of text and 24 bytes of BSS in both builds.

| Region | Master bytes | Scheduler bytes |
|---|---:|---:|
| Flash | 389492 | 401544 |
| AXI SRAM | 285696 | 324328 |
| DTCM | 120632 | 115736 |
| ITCM | 61688 | 61688 |
| Shared D2 | 137600 | 137600 |

Run `python3 Scripts/Tests/CalcData/resources.py path/to/cm7.elf path/to/build` with an unstripped ELF and GCC -fstack-usage reports. The six AXI pools occupy 34087 bytes. The calibration occupies 4992 bytes in an 8192-byte sector. The largest individual CalcData stack frame changed from 2056 to 88 bytes. This excludes callees and interrupt nesting. Registration uses 72 bytes per recursive call with a depth limit of eight.

The default two-bank calibration runs all 206 registered step instances. It uses 381 edges, 461 input bindings, 247 outputs, 21 axis contexts and four PREVIOUS slots. The limits are 256 instances, 1024 inputs, 384 outputs, 96 axes and 32 PREVIOUS slots.

Each PREVIOUS input reads the final value and validity from the last completed pass. Consumers of the same parameter share one slot. The first pass starts with invalid slots. Both IAT alpha tables run for each bank, so both feedback paths must use PREVIOUS even when only one model is selected.

Target measurements remain open. Record CPU clock, cache settings, optimization and pass count. Measure initialization, CalcData and the full slow loop separately, including average and maximum cycles during startup, idle, two-bank operation, sensor loss and map changes. Verify stack high-water marks and the CM4 mirror on the board.
