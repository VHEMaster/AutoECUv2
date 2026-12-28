# AutoECUv2

**Open-source engine control firmware for a custom STM32H745-based ECU.**

AutoECUv2 is a modular, dual-core STM32H7 firmware project for engine management, crank-angle-based ignition and injection, sensor acquisition, actuator control, persistent calibration, and automotive communications. It is an independent hardware-specific engineering project, not a drop-in firmware image for arbitrary ECU boards.

> **Project status** — Update both cores together and use the matching [TunerStudio definition](#tunerstudio). Hardware integration and on-vehicle validation are ongoing.

The **Cortex-M7** handles engine calculations, time-critical scheduling, actuators, and persistent configuration. The **Cortex-M4** handles communications: Classic CAN / CAN FD, Signals and Router, ISO-TP, OBD-II / UDS, DoIP, RS-422, USB, lwIP/PPPoS and the TunerStudio protocol.

## Highlights

- CKP/CMP synchronization and crank-angle-based ignition, injection, ADC/knock-window and cylinder-balance processing.
- Configurable sequential, semi-sequential and wasted-spark ignition/injection groups, timing compensation and transition to phased operation.
- Absolute-timestamp output pulse queues with ordered insertion, per-output cleanup and configurable late-event policies.
- Engine calculations using calibration tables, sensor-source priority, startup/warm-up/idle logic, per-bank data and per-cylinder corrections.
- Runtime parameter registry with validity flags, INTERNAL/EXTERNAL/DIAG/SIMULATED sources, resolved FINAL values and dual-core publication.
- Electronic throttle (ETC), stepper idle valve, L9960 and other external device drivers, auxiliary control modules, and ignition power handling.
- **PowerModing with coordinated engine rundown:** timing output inhibition, ETC/Stepper rundown targets, actuator parking and AWAKE requests from Flash/QSPI.
- Configuration stored in two external QSPI copies with metadata and CRC verification, asynchronous state machines and default recovery.
- Classic CAN and CAN FD, configurable CAN signals, routing, ISO-TP and selected diagnostic services.
- RS-422 DMA communication; USB Full Speed WinUSB, CDC VCP or composite; IPv4 PPPoS and DoIP.
- [TunerStudio](#tunerstudio) dashboards, data logging and calibration with explicit flash storage over USB CDC VCP, TCP or direct RS-422.
- Dual-core IPC, inter-core RPC, MDMA-backed parameter mirroring and FIFO-based external parameter updates.
- STM32CubeIDE dual-core build/debug configurations and Windows command-line flashing scripts.

## Capabilities and maturity

| Area | Current `master` implementation |
| --- | --- |
| Crank/cam synchronization | Regular 60-2 and 36-2 CKP patterns; single-pulse CMP processing and phase synchronization. |
| Ignition and injection | Angle scheduling, sequential and semi-sequential operation, wasted-spark outputs, configured groups, voltage/injector lag and cylinder corrections. |
| Output scheduler | Absolute timestamps, chronological insertion, minimum width checks, keep-end/keep-width policies and output cleanup. |
| Engine calculations | Configurable airflow/charge, fueling, AFR and ignition targets, temperature compensation, startup and idle targets. |
| Runtime parameters | Validity-aware source resolution and common global/bank parameter access; external updates and CM4-readable snapshots. |
| Sensors | CKP, CMP, throttle/pedal, manifold pressure, airflow, temperatures, speed, oil-pressure and other component integrations. |
| Actuators | ETC, TLE4729G stepper, L9960, ignition power and auxiliary modules. Some subsystems remain under active development. |
| PowerModing | Requested operating states, debounce, state flags, per-user requests, rundown/inhibition and final SHUTDOWN acceptance. |
| Rundown | Timings inhibit additional pulses, CalcData supplies ETC/Stepper rundown targets, and actuators retain power requests while parking. |
| Cylinder balance | Per-cylinder metrics from crankshaft timing around combustion events. |
| Knock acquisition | Crank-angle-triggered ADC/DMA sampling windows; DSP detection and automatic correction are not complete. |
| CAN | Classic CAN / CAN FD, standard/extended identifiers, configurable bitrates, signal encoding/decoding and routing. |
| Diagnostics | ISO-TP transmit/receive, selected OBD-II / UDS services and DoIP over PPP; not complete standards conformance. |
| USB and serial IP | DMA-backed RS-422, USB WinUSB/CDC/composite, lwIP 2.2.1 in bare-metal CM4 mode, PPPoS and TCP/UDP services. |
| [TunerStudio](#tunerstudio) | Controller identification, live data, calibration page reads and writes, curve and table editors. Supports adaptation maps and asynchronous QSPI saves. |
| Persistent configuration | Versioned sections, dual flash copies, CRC checks, async load/save/default, memory mapping and fallback behavior. |
| VVT / KWP | Configuration/API groundwork; operational support is incomplete. |

## Hardware platform

Target MCU: **STM32H745IIT6** with Cortex-M7 and Cortex-M4 on a custom ECU board. Adaptations to other boards require changes to hardware mappings, supply circuits, clocks, linker regions, pin/timer assignments and the associated device configuration.

| Device | Role |
| --- | --- |
| ST L9966 | Analog/digital inputs and input acquisition over SPI. |
| ST L9960 | H-bridge actuator driver. |
| Infineon TLE6240GP | Low-side output driver, including configurable relay outputs. |
| Infineon TLE4729G | Stepper-motor/idle-valve driver. |
| Bosch CJ125 | Wideband lambda sensor interface and associated heater handling. |
| MAX31855 | Thermocouple interface. |
| External QSPI flash | Calibration and configuration storage. |

Start with [the CubeMX project](AutoECUv2.ioc), [board pins](CM7/Core/Inc/main.h), and [hardware configuration](ECU/Config/Hardware). IgnPower's current defaults use **`ECU_IN_PORT2_PIN15`** for the key signal through L9966, and **`ECU_OUT_PORT1_PIN16`** for its relay output through TLE6240. These are firmware mappings, not a specification of a universal wiring scheme.

## Architecture

The source is divided by responsibility rather than by MCU image:

| Layer | Responsibility | Directory |
| --- | --- | --- |
| Drivers | GPIO/SPI/CAN, RS-422, USB, flash, CRC, timekeeping, queued pulses and acquisition. | [ECU/Drivers](ECU/Drivers) |
| Devices | External IC initialization, register protocols and state machines. | [ECU/Devices](ECU/Devices) |
| Sensors | Measurements, conversion, validity, CKP/CMP decoding and diagnostics. | [ECU/Sensors](ECU/Sensors) |
| Core / CalcData | Engine calculations, runtime parameter sources, tables and calculated targets. | [ECU/Core](ECU/Core) |
| Timings | Ignition, injection, cylinder balance and knock-window event scheduling. | [ECU/Timings](ECU/Timings) |
| Modules | ETC, boost, ignition power and auxiliary-control behavior. | [ECU/Modules](ECU/Modules) |
| PowerModing | Arbitration of operating-mode requests and shutdown state machine. | [ECU/PowerModing](ECU/PowerModing) |
| Communication | Signals, Router, ISO-TP, diagnostic services, DoIP, PPPoS and tuning transports. | [ECU/Communication](ECU/Communication) |
| MiddleLayer | Initialization, wiring, callbacks, foreground and periodic loops. | [ECU/MiddleLayer](ECU/MiddleLayer) |
| Config | Board/device mappings, calibration, versioned types, storage and IPC configuration. | [ECU/Config](ECU/Config) |

Time-critical work is split across timer/EXTI callbacks and periodic fast/slow/communication loops, with foreground service processing. DMA supports acquisition and transport; MDMA supports memory moves and CRC staging. Selected routines use ITCM placement and cache-aware transfer handling.

### Runtime parameter virtualization and CalcData

[Common parameters](ECU/Config/Common) identify an entity, type, instance, read/write direction and parameter. Each runtime value carries data and validity. CalcData maintains separate source values and a resolved result:

| Source | Priority / use |
| --- | --- |
| `SIMULATED` | Highest-priority simulation override. |
| `DIAG` | Diagnostic override channel; infrastructure exists without implying universal diagnostic write support. |
| `EXTERNAL` | External updates, including decoded incoming CAN Signals. |
| `INTERNAL` | ECU-measured or calculated values. |
| `FINAL` | Resolved value used by calculations/consumers and exposed to communication services. |

[CalcData](ECU/Core/CalcData/Core/Src/calcdata_plan.c) builds an execution plan from the dependencies declared by each calculation. The scheduler orders current-cycle inputs before their consumers. Each step publishes its internal result and resolves the FINAL value using the configured source policy. [Simulation](ECU/Core/CalcData/Core/Src/calcdata_simulation.c) is enabled by default for selected inputs. Check these overrides when comparing dashboard readings with physical sensors.

The default engine has two banks and four cylinders. The firmware supports up to two banks and eight cylinders. Before each slow cycle, CalcData checks the configured bank count, cylinder count and cylinder assignments against the last build attempt. A change invalidates the previous outputs and rebuilds the plan. Only a successful build activates the new topology. If the build fails, calculations stop until another topology change or a successful calibration write triggers a retry.

Calculations include per-bank airflow and charge, fueling, ignition, idle targets, startup/warm-up parameters, and runtime flags. Internal airflow is represented in kg/h, manifold temperature in °C and charge/injection mass in mg per cylinder cycle. Global MAF is aggregated from active banks, not redistributed into individual banks if overridden.

[ETC](ECU/Core/CalcData/Outputs/Src/ETC) and [Stepper](ECU/Core/CalcData/Outputs/Src/Stepper) use dedicated targets for startup, idle and rundown. The [engine rotation logic](ECU/Core/CalcData/Inputs/Src/EngineState/calcdata_engine_rotation.c) retains `RUNDOWN_FLAG` so a late drop in RPM during shutdown does not restore startup targets.

### Dual-core execution and IPC

| Core | Responsibilities |
| --- | --- |
| **CM7** | Engine calculations, timing, sensor and actuator handling, PowerModing, calibration and external QSPI configuration storage. |
| **CM4** | FDCAN, RS-422, USB Device, ISO-TP, Router, Signals, OBD-II/UDS, DoIP, PPPoS and TunerStudio protocol. |

Both projects compile from the shared ECU tree with `CORE_CM7`/`CORE_CM4` selectors. [Multicore IPC](Multicore/Ipc) includes shared memory, FIFO, buffered/direct transfer and nonblocking RPC. CM7 configures many CM4 communication components via RPC; [global configuration IPC](ECU/Config/Global/Src/config_global_ipc.c) supports offset-based RAM access independently of persistent saves.

CM7 owns the runtime parameter sources and mirrors five pools into shared D2 SRAM using MDMA (with CPU-copy fallback during initial publication). CM4 uses the mirror for output Signals, diagnostic reads and TunerStudio runtime data. Publication is not an atomic multi-value snapshot: a reader can observe values from adjacent updates.

Incoming Signals follow a different path: CM4 writes parameter ID plus value/validity to IPC FIFO 1 towards CM7, which processes EXTERNAL changes before the slow CalcData pass. Normal FIFO writes are nonblocking; under sustained saturation they can be lost. Timeout invalidation uses retries.

#### IPC memory configuration

| Component | Current capacity / role |
| --- | --- |
| [FIFO](ECU/Config/Ipc/Inc/config_ipc_fifo.h), instance 1 CM4 → CM7 | 128 allocated external-parameter entries (127 usable in the ring). |
| FIFO instance 2 | Allocated but currently unused by this path. |
| [Buffer](ECU/Config/Ipc/Inc/config_ipc_buffer.h) instances 1/2 | 16 KiB and 64 descriptors per direction. |
| [RPC](ECU/Config/Ipc/Inc/config_ipc_rpc.h) instance 1 | 8 KiB per direction for communication and configuration calls. |
| [Shared Memory](ECU/Config/Ipc/Inc/config_ipc_sharedmemory.h) | Instance 1: 48 KiB runtime mirror. Instance 2: 1 KiB, **unused on master**. |

Both cores must be built with matching IPC layouts and flashed from the same revision. Inspect linker maps and shared D2 SRAM utilization when increasing capacities.

### Output scheduling and synchronization

[QueuedPulses](ECU/Drivers/QueuedPulses) schedules output transitions by absolute timestamp, inserts events chronologically, and handles late requests with **keep end** or **keep width** policies. It also checks minimum pulse width and the usable timer horizon. Ignition and injection use this queue, including cancellation/cleaning when timing inputs become invalid.

CKP/CMP data select phased or semi-sequential computation. Injection coordinates per-cylinder handover to phased operation when cam synchronization becomes available. Cylinder balance and knock-window acquisition share crank-angle timing infrastructure.

## PowerModing and engine shutdown

**This section describes the implementation in `master`, not the experimental selectable power-cut/sleep strategies developed on other branches.**

[PowerModing](ECU/PowerModing) arbitrates requests from IgnPower, Timings, ETC, Stepper, Flash/QSPI, diagnostics and other users. Each user requests a minimum operating level; the highest active, non-ignored request governs state progression. Requests are separate from state flags indicating physical engine activity, and transitions have configurable per-state debounce.

The existing modes include `SHUTDOWN`, `AWAKE`, `IGN_INHIBITED`, `IGN_RUNDOWN`, `IGN_TURBOTIMER`, `IGNITION`, `CRANKING` and `RUNNING`. The request enum includes `SHUTDOWN`, `AWAKE`, `IGN_INHIBITED`, `IGN_TURBOTIMER`, `IGNITION` and `RUNNING`. A normal stopped-engine rundown follows a path such as:

```text
RUNNING / CRANKING / IGNITION
             |
          key off
             v
       IGN_RUNDOWN
             |
       engine stops
             v
      IGN_INHIBITED
             |
   actuator requests clear
             v
           AWAKE
             |
   other requests clear
             v
          SHUTDOWN
```

This is a logical progression, not a guarantee that the ECU supply is physically removed at its end. A new ignition request can reverse the sequence subject to the state machine and debounce settings. A final `SHUTDOWN` acceptance delay is configured (default **200 ms**); the requested physical shutdown action is not yet wired to a complete selectable relay/sleep power strategy on `master`.

### IgnPower, Timings and the final combustion events

[IgnPower](ECU/Modules/IgnPower) debounces the configured ignition input (default **20 ms** on/off), requests `IGNITION` while active, and drives its configured output relay according to the current PowerModing level. **In current `master`, the output is active at `IGN_INHIBITED` and higher, and inactive in `AWAKE`/`SHUTDOWN`.** It is not yet the second self-hold relay of a fully implemented two-relay power-cut design.

[Timing Base](ECU/Timings/Base/Src/timing_base.c) owns the Timings PowerModing interaction. Once CKP is valid, it holds an `IGN_INHIBITED` request; on invalid CKP or base reset it releases that request and cleans scheduled outputs. On `IGN_RUNDOWN` or lower, its inhibition flag instructs the existing injection/ignition planners to stop issuing repeated pulses:

1. Injection allows the concluding injection event for each cylinder, then prevents further injection in that cylinder.
2. Ignition uses the resulting inhibition markers to allow a corresponding concluding spark and prevent further ignition scheduling.
3. For paired/shared outputs, the planner accounts for the matching cylinder's marker instead of scheduling extra special wasted-spark pulses.
4. Previously queued output events are handled by the pulse scheduler; the higher-level power request is maintained according to CKP validity, rather than an additional physical-pulse-completion accounting state machine.

The final spark remains subject to the normal ignition-allow and scheduling checks. In particular, if the normal `allowed` gate suppresses the concluding spark, the implementation can mark that cylinder inhibited without a new spark; this known edge case is not fixed on `master`.

### ETC and Stepper rundown

CalcData supplies dedicated rundown targets for ETC and the idle-control Stepper. The `RUNDOWN_FLAG` is latched after an actual run-up and is cleared when the ignition operating state resumes; this avoids a target jump when RPM decreases near the end of a shutdown.

The Stepper driver ([TLE4729G FSM](ECU/Devices/TLE4729G/Src/tle4729_fsm.c)) keeps its `IGN_INHIBITED` power request during rundown and homing. On `IGN_INHIBITED` it stops accepting normal position goals, follows its existing homing/parking sequence and releases the request after reaching the configured home position with no movement remaining. If the engine stops before the rundown position is reached, homing can begin from the current position. ETC participates through its configured rundown and parking logic; both subsystems require bench validation with real loads and power sequencing.

### Flash/QSPI and shutdown readiness

Flash/QSPI operations request `AWAKE` while locked, so ongoing work retains a logical minimum mode even after the ignition loads have been inhibited. The PowerModing FSM recomputes requests around state changes, including a critical-section check before publishing a transition. The shutdown coordinator must not physically interrupt power merely because the key input is off while a higher request is active.

In `master` there is **no configuration switch** for two-relay self-hold versus retained-MCU sleep, **no dual-core low-power wake coordinator**, and **no FDCAN identifier-based wake-from-sleep filter**. These features were developed separately and are deliberately not presented here as merged. The current MCU run/stop behavior and real power removal depend on the board's external supply circuit.

Relevant sources: [PowerModing state machine](ECU/PowerModing/Src/powermoding_fsm.c), [PowerModing configuration](ECU/Config/Versioned/Calibration/Inc/versioned_powermoding.h), [IgnPower](ECU/Modules/IgnPower/Src/ignpower.c), [Injection](ECU/Timings/Injection/Src/timing_injection.c), [Ignition](ECU/Timings/Ignition/Src/timing_ignition.c), and [Stepper](ECU/Devices/TLE4729G/Src/tle4729_fsm.c).

## Communication

### CAN, Signals, ISO-TP and diagnostics

| Component | Current behavior |
| --- | --- |
| [CAN driver](ECU/Drivers/Can) | Standard/extended IDs, Classic CAN and CAN FD, DLC/length checking and configurable nominal/data bitrates. |
| [Signals](ECU/Communication/Signals) | RX/TX definitions, scaling, signedness, Intel/Motorola bit layouts, counters, CRCs and timeout invalidation. Incoming values update EXTERNAL via IPC; outgoing values use FINAL. |
| [Router](ECU/Communication/Router) | Matching frame formats, delivering incoming Signals and routing diagnostic traffic. |
| [ISO-TP](ECU/Communication/ISOTP) | Single/segmented TX/RX, flow control, sequence checking, timeouts and extended length encoding. |
| [OBD-II](ECU/Communication/OBD2) / [UDS](ECU/Communication/UDS) | Selected diagnostic and data-reading services. Service coverage is incomplete. |

Classic CAN supports payloads up to **8 bytes**; CAN FD permits 12/16/20/24/32/48/64-byte payloads in addition to the shorter classic lengths. CAN FD extended Single Frame and First Frame encodings are implemented, but **`ISOTP_PAYLOAD_LEN_MAX` is 1024 bytes** in this revision. This is not arbitrary-length ISO-TP support.

The configured CAN defaults are **500 kbit/s nominal / 1 Mbit/s data**, with FDCAN enabled. ISO-TP instances default to Classic CAN independently of controller capabilities. See [CAN defaults](ECU/Config/Communication/Src/config_can.c) and [ISO-TP defaults](ECU/Config/Communication/Src/config_isotp.c).

OBD-II common parameters can expose both measured and calculated FINAL values. The existing defaults link Mode 01 PID `0x0F` to calculated manifold air temperature (bank 1) and PID `0x10` to total calculated airflow, converting the internal kg/h into diagnostic units.

### RS-422, USB and PPPoS

| Component | Current behavior |
| --- | --- |
| [RS-422](ECU/Drivers/Rs422) | USART1 full duplex, 4096-byte circular DMA RX, overrun detection, zero-copy receive spans and 8192-byte DMA TX buffering. |
| [USB](ECU/Drivers/Usb) / [usbd-static](usbd-static) | USB Full Speed; WinUSB, CDC VCP or composite; registered callbacks and session/connection handling. |
| [LwIPDrv](ECU/Communication/LwIPDrv) | Bare-metal lwIP/PPPoS service on CM4 with transport arbitration and recovery. |
| [lwIP options](lwip-static/Inc/lwipopts.h) | IPv4 with raw TCP/UDP, `NO_SYS=1`, PPP MRU 480, TCP MSS 440; sockets/netconn/Ethernet disabled. |

The default serial bitrate is **3 Mbaud**. USB interface buffers provide a 1024-byte RX ring, 2048-byte TX ring, 64-byte receive packet and 256-byte transmit staging buffer. PPPoS presents the ECU as **10.77.0.2** with peer **10.77.0.1**; LCP echo uses a default one-second interval with a three-failure threshold.

After PPP negotiation, `ping 10.77.0.2` verifies the IP path. WinUSB carries a PPP byte stream over vendor-specific USB bulk endpoints and does not appear as a native Ethernet adapter; MS OS 2.0 descriptors support automatic WinUSB driver binding on compatible Windows systems.

#### USB modes

| Mode | VID:PID |
| --- | --- |
| Composite WinUSB + CDC VCP | `0483:5743` |
| WinUSB only | `0483:5744` |
| CDC VCP only | `0483:5745` |

USB reset/disconnect invalidates transport sessions. With VBUS sensing disabled, suspend is treated as transport loss; a genuine suspend cannot always be distinguished from a disconnected cable. VCP can track DTR or the first data packet, but not every client reliably reports port closure.

#### Default transport assignment

| Transport | PPPoS | Direct TunerStudio |
| --- | --- | --- |
| RS-422 | Enabled | Disabled |
| WinUSB | Enabled | Not applicable |
| CDC VCP | Disabled | Enabled |

Only one transport owns an active PPP session. Direct TunerStudio reserves its chosen serial path; transport changes wait for PPP release and TX drain and use recovery timeouts. See [RS-422](ECU/Config/Communication/Src/config_rs422.c), [USB](ECU/Config/Communication/Src/config_usb.c), [LwIPDrv](ECU/Config/Communication/Src/config_lwipdrv.c) and [TunerStudio](ECU/Config/Communication/Src/config_tunerstudio.c) defaults.

### Diagnostics over IP (DoIP)

[DoIP](ECU/Communication/DoIP) runs on the established PPP IPv4 connection over TCP and UDP. The default diagnostic port is **13400**, protocol version `0x02`, and logical ECU address `0x1000`. Current code includes vehicle identification/discovery, announcements, routing activation, alive checks, diagnostic acknowledgments and routing to selected OBD-II/UDS handlers.

Defaults permit up to eight TCP diagnostic connections and a 1024-byte diagnostic payload. Sessions are reset on PPP transport loss. This is an implemented development transport, **not a declaration of complete ISO 13400 or UDS conformance**.

### TunerStudio

#### Connect over USB

1. Use the [AutoECUv2 1.35 controller definition](Docs/TunerStudio/AutoECUv2_Calibration_1.35_RT1070-ADAPT.ini) when creating the TunerStudio project. Download the raw INI file from GitHub.
2. Connect the ECU and select its USB CDC virtual COM port. Direct VCP is enabled by default and works without a PPP session.
3. Run **Test Port**. The expected controller signature is `rusEFI AutoECUv2-CAL-RT1070-ADAPT`. If it differs, use the definition supplied with the installed firmware.
4. Read the controller settings before editing and save a local backup of the tune.

**Edits take effect in RAM.** Use **Adaptations → Commands → Burn Storage → Burn All Changes** to persist all modified sections. Check the command result and wait for the flash operation to finish with result zero. The progress display counts completed storage operations. The supplied definition leaves native automatic Burn disabled.

The storage dialog also controls ignition-off saves in AWAKE. By default the ECU saves modified adaptations. Saving ordinary configuration and saving a base map together with corrections after Apply are separate options, both off by default. Use **Burn Storage Settings** to retain these preferences.

**Apply** folds the selected VE correction into the shared base map and adjusts residuals for all active banks. **Apply Group** uses their mean. Both require inherited axes throughout the group. **Apply All Adaptations** skips independent groups and reports the count. **Apply and Burn** saves both sections together. This includes other edits in those sections. Thresholds, windows and independent axes belong to CalcData settings and have their own Burn command.

The ECU consumes manually entered corrections. Automatic learning and accumulation of cell statistics are pending. Changing a correction clears that cell's confirmation and time counters. Editing the base map leaves them intact. Some devices and communication drivers require reinitialization after configuration changes. Assign active cylinders to remaining banks before reducing the bank count.

#### Connections and data

TCP is available at `10.77.0.2:2000` over the default PPP link. Direct RS-422 requires `rs422_enabled` in the [TunerStudio configuration](ECU/Config/Communication/Src/config_tunerstudio.c) and reserves that serial port for TunerStudio. The three transports share one packet buffer. The first transport to start a recognized request owns the session until release or three seconds of inactivity.

CM4 assembles fragmented commands and transfers up to 512 data bytes per request. The controller supports identification (`Q`), runtime reads (`A`), page reads (`r`) and page writes (`w`). The RT1070 layout contains 853 FINAL values and 217 IO values resolved through the configured sensor and module assignments. The status tail reports storage activity, results and page revisions. The logger exposes the full set. The gauge menu offers a smaller selection.

The definition includes 75 calibration table pages, 48 settings pages, 26 adaptation pages and one read-only index page for fixed-step sensor curves. CM4 serves the index page locally and forwards calibration requests to CM7 through IPC.

#### Definition and parameter references

| File | Purpose |
| --- | --- |
| [TunerStudio_INI.md](Docs/TunerStudio/TunerStudio_INI.md) | Update the controller definition after firmware changes and verify page layouts, runtime channels, units, editors and dashboard bindings. |
| [CAN and OBD2 parameter lookup](Docs/TunerStudio/AutoECUv2_CAN_OBD2_Parameter_IDs.html) | Download and open the HTML file locally to find a parameter by log name, copy its packed ID or decode an existing ID. |
| [AutoECUv2_CAN_OBD2_Parameter_IDs.md](Docs/TunerStudio/AutoECUv2_CAN_OBD2_Parameter_IDs.md) | Rebuild and verify the offline lookup from the controller definition, including parameter bitfields and CAN frame identifiers. |

## Configuration and persistent storage

Configuration is divided among [Hardware](ECU/Config/Hardware), [Devices](ECU/Config/Devices), [Sensors](ECU/Config/Sensors), [Timings](ECU/Config/Timings), [Modules](ECU/Config/Modules), [Calibration](ECU/Config/Calibration), [Communication](ECU/Config/Communication), [Common parameters](ECU/Config/Common), [IPC](ECU/Config/Ipc), and the [global/versioned/flash integration](ECU/Config/Global).

The storage layer holds configuration sections in **two external QSPI copies**, validates their metadata and CRCs, and uses asynchronous operations for load/save/default and recovery. CRC and staging work use MDMA; CRC handling covers unaligned prefixes and trailing bytes. QSPI transfer logic supports requests larger than 64 KiB and memory-mapped reads. Busy polling remains the completion criterion for flash program/erase, rather than only fixed delays.

The [startup sequence](ECU/Core/Core/Src/core_init_fsm.c) loads configuration before initializing dependent components. Invalid sections fall back to compiled defaults. Base maps and corrections occupy separate sections. If a paired save was interrupted, the loader checks the backup pair before accepting a mismatched generation. If neither pair is consistent, it restores defaults for both.

When editing configuration structures, keep field alignment and both-core build settings consistent. Recheck the calibration page offsets and lengths using the [INI maintenance guide](Docs/TunerStudio/TunerStudio_INI.md), even when the runtime channel count is unchanged.

## Repository layout

| Path | Contents |
| --- | --- |
| [ECU](ECU) | Shared source modules, drivers and configuration for both cores. |
| [CM7](CM7) / [CM4](CM4) | STM32CubeIDE projects, startup code, linker scripts and peripheral integration. |
| [Common](Common) | Common utilities, types and timing helpers. |
| [Drivers](Drivers) / [Middlewares](Middlewares) | Bundled STM32 HAL/CMSIS and middleware sources. |
| [Multicore](Multicore) | Inter-core startup and IPC components. |
| [Math](Math) | Numeric and interpolation routines. |
| [lwip-static](lwip-static) / [usbd-static](usbd-static) | CM4 static-library projects for networking and USB classes. |
| [Scripts](Scripts) | Launch configurations and Windows flashing scripts; see [Scripts README](Scripts/README.md). |
| [Docs/TunerStudio](Docs/TunerStudio) | Controller definition, CAN and OBD2 parameter lookup and maintenance guides. |
| [AutoECUv2.ioc](AutoECUv2.ioc) | STM32CubeMX configuration. |
| [LICENSE](LICENSE), [LICENSING.md](LICENSING.md), [NOTICE](NOTICE) | License and attribution information. |

## Getting started

### Prerequisites

- Git and [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) with its ARM GCC toolchain.
- A compatible AutoECUv2 board and ST-LINK-compatible debug probe for hardware execution.
- Optional [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) and Windows PowerShell 5.1 for command-line flashing.

The committed CubeMX baseline records **STM32CubeMX 6.8.1** and **STM32Cube FW_H7 V1.11.1**. That documents the project baseline, not exhaustive compatibility with newer toolchains. HAL, CMSIS and middleware dependencies are checked into the repository.

### Clone and import

```sh
git clone https://github.com/VHEMaster/AutoECUv2.git
cd AutoECUv2
```

1. In STM32CubeIDE, use **File → Import → General → Existing Projects into Workspace**.
2. Import `AutoECUv2_CM7`, `AutoECUv2_CM4`, `lwip-static_CM4` and `usbd-static_CM4` from the repository.
3. Keep the original directory structure: projects reference the shared ECU/Common/Drivers/Multicore sources.
4. Select `Build_Debug` for all four projects. Build `lwip-static_CM4` and `usbd-static_CM4` first, followed by `AutoECUv2_CM4` and `AutoECUv2_CM7` from the **same commit**.

The library builds produce `liblwip-static_CM4.a` and `libusbd-static_CM4.a`; CM4 links the corresponding build-configuration archives. CM4 and CM7 produce separate firmware images. Project settings are maintained in STM32CubeIDE files; there is no standalone root CMake/Make build in this snapshot.

### Debugging and flashing

Use the committed linker/startup and hardware definitions when configuring the probe, reset, flash address and core selection. The cores coordinate startup using HSEM. The [Scripts](Scripts) directory contains individual CM7/CM4 launch configurations, the `AutoEcuV2_DualCore Debug` group and [external flashing instructions](Scripts/README.md). Configure debugger and serial/probe selections for the actual board before launching.

For board-porting work, inspect the `.ioc` first; treat CubeMX regeneration as a separate, reviewed source change.

## Development status and outstanding work

The following are current limitations or active work areas, not an announced release schedule:

- **Physical shutdown strategy:** PowerModing state/request machinery and actuator rundown are in `master`; selectable self-hold relay shutdown, MCU sleep and CAN-ID wakeup are **not**.
- **Rundown edge cases:** Concluding ignition still depends on the ordinary scheduling/allow gate. Recheck loss of spark when ignition is temporarily disallowed, plus unusual shared-output configurations, with scope traces on hardware.
- **Actuator and accessory integration:** ETC and Stepper parking paths exist; fuel-pump, cooling-fan and indication coordination is still under development. Final power sequencing needs board-level confirmation.
- **Calibration** — Verify storage recovery and page refresh on the target hardware with the matching controller definition.
- **Knock processing:** DSP detection, filtering and closed-loop corrections remain unfinished.
- **Communications:** broaden ISO-TP capacity if needed; improve OBD-II/UDS/DoIP coverage, interoperability, fault recovery and CAN/USB/PPPoS load testing.
- **Tuning:** add persistent calibration writes and verify how configuration changes take effect across subsystems. Test reconnects and sustained logging on all three transports.
- **Control modules:** finish VVT, KWP and other partial subsystem implementations.
- **Validation:** expand regression coverage for engine timing, synchronization loss, power transitions, flash failures, cache/IPC coherency and output behavior under real load.

Testing methods must be distinguished: source inspection, host tests with mocked HAL, ARM builds, bench measurements and running-engine validation provide different levels of confidence. No general roadworthiness or emissions certification is claimed.

## Contributing

Focused issues, documentation, board-porting notes and testable fixes are welcome through [GitHub issues](https://github.com/VHEMaster/AutoECUv2/issues) and pull requests. Please include the firmware revision, board and wiring, configuration, steps to reproduce, expected/actual behavior and any useful logs or scope captures. For changes to timing, IPC, flash or power handling, describe concurrency and shutdown implications and state what was verified.

## License

Project-owned AutoECUv2 material is described as **GPL-3.0-only**, subject to attribution and limited linking exceptions in [LICENSING.md](LICENSING.md). See [LICENSE](LICENSE) and [NOTICE](NOTICE). Bundled/adapted third-party material retains its own terms; see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for the inventory and remaining checks. Confirm relevant relicensing rights and upstream component terms before redistributing.

Maintained by [VHEMaster](https://github.com/VHEMaster).
