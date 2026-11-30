# AutoECUv2

**Open-source engine control firmware for a custom STM32H745-based ECU.**

AutoECUv2 brings crank-angle scheduling, engine calculations, sensor acquisition, actuator control, Classic CAN / CAN FD diagnostics, Diagnostics over IP (DoIP), and serial and USB communication into a modular C firmware project. It is an independent automotive engineering project built around dedicated ECU hardware and the STM32H7 platform.

The project emphasizes explicit hardware integration, configurable engine behavior, and predictable execution of time-critical work. The Cortex-M7 runs engine control and owns persistent configuration. The Cortex-M4 runs the communication stack, including Classic CAN / CAN FD, ISO-TP, Router, Signals, diagnostic services, DoIP, USB Device, lwIP PPPoS over RS-422 / WinUSB / USB CDC, and the experimental TunerStudio transport layer.

**Status: active development.** Core engine-control components are implemented, while some communication services and control modules remain partial or experimental. Vehicle validation and standards conformance testing remain ongoing.

## Highlights

- Crankshaft and camshaft synchronization with angle-based ignition, injection, and ADC acquisition scheduling.
- Layered integration of automotive interface ICs, physical sensors, engine calculations, and control modules.
- Configurable engine calculations with lookup tables, source selection, fallback values, and per-bank/per-cylinder corrections.
- Unified runtime parameter registry for measured and calculated values, with validity-aware source selection, simulation, external overrides, and communication access.
- Electronic throttle, boost-control valve, idle-control, fuel-pump, and cooling-fan logic.
- Classic CAN and CAN FD frames up to 64 bytes, configurable signal packing/decoding, and routing in both directions.
- ISO-TP TX/RX over Classic CAN and CAN FD, plus a subset of OBD-II and UDS diagnostics.
- RS-422 with circular DMA reception, overrun detection, zero-copy RX, and buffered DMA transmission.
- USB Full Speed with standalone WinUSB, standalone CDC virtual COM port (VCP), or composite WinUSB + CDC operation.
- IPv4 PPPoS over RS-422, WinUSB, or VCP, with transport arbitration, link recovery, and DoIP over TCP/UDP.
- TunerStudio transport scaffolding over TCP/IP, RS-422, and VCP; the application protocol remains an echo-test stub.
- Dual-core IPC with MDMA-backed runtime parameter mirroring, FIFO-based external parameter updates, and independently configurable channel capacities.
- Single-core and dual-core CubeIDE launch configurations and Windows command-line flashing scripts.
- Versioned configuration structures, redundant external QSPI flash storage with CRC checks, and default-configuration recovery.
- Absolute-timestamp output pulse queues, chronological insertion, and configurable late-pulse policies.
- Foreground, periodic, and event-driven execution, with hardware timers, DMA acquisition, and MDMA-backed memory/CRC transfers.

## Capabilities and maturity

| Area | Current implementation |
| --- | --- |
| Engine synchronization | Regular 60-2 and 36-2 crank patterns; single-pulse camshaft decoding. |
| Ignition | Angle-based scheduling with sequential, semi-sequential, and wasted-spark modes. |
| Injection | Phased and semi-sequential scheduling, phase-aware handover to sequential operation, configurable groups, injector lag compensation, and fuel-pressure/per-cylinder corrections. |
| Output pulse scheduling | Absolute timestamps, chronological queue insertion, per-output reset, and keep-end / keep-width late policies. |
| Engine calculations | Configurable MAP/TPS/MAF-based charge calculations, temperature compensation, AFR targets, ignition and injection calculations, and idle-control logic. |
| Runtime parameters | Common registry for devices, sensors, modules, timings, and CalcData; separate source values and resolved FINAL values. Calculated global and bank parameters can be simulated or overridden and exposed to communication services. |
| Sensors | CKP, CMP, pedal and throttle position, manifold pressure, airflow, intake/coolant/exhaust temperature, vehicle speed, and oil pressure/temperature components. |
| Actuator modules | Electronic throttle, boost-control valve, fuel pump, cooling fan, ignition power, and indication. Integration and validation are ongoing. |
| Cylinder balance | Per-cylinder metrics derived from crankshaft timing around combustion events. |
| Knock acquisition | Crank-angle-triggered ADC sampling windows and DMA buffering. DSP-based knock detection and automatic knock correction are development work. |
| CAN / CAN FD | Configurable arbitration/data bitrates and bit-rate switching; Classic CAN frames up to 8 bytes and CAN FD frames up to 64 bytes. |
| CAN signals | Configurable scaling and packing/decoding, Intel/Motorola layouts, signed/unsigned values, counters, and CRC support. Incoming signals update EXTERNAL parameters through IPC; outgoing signals read FINAL values. |
| Serial IP | lwIP 2.2.1 in bare-metal mode on CM4, with a PPPoS server over RS-422, WinUSB, or USB CDC VCP; optional Windows Direct Cable handshake and LCP echo monitoring. |
| USB | Full Speed device with runtime-selectable WinUSB, CDC VCP, and composite modes; registered class and bus callbacks, buffered I/O, and session tracking. |
| DoIP | TCP diagnostic connections, UDP discovery and vehicle announcements, routing activation, alive checks, and Router integration with selected OBD-II / UDS services. Interoperability validation is ongoing. |
| TunerStudio | TCP, RS-422, and VCP transport integration and byte echo; TunerStudio command framing and tuning services are not implemented yet. |
| Diagnostics | ISO-TP TX/RX for Classic CAN and CAN FD, extended Single Frame and First Frame length encoding, and selected OBD-II live-data/vehicle-information and UDS read-data services. OBD-II can expose calculated parameters through common parameter linkage. The current ISO-TP payload buffer is limited to 1024 bytes. |
| Configuration storage | Versioned sections, two flash copies, CRC validation, asynchronous load/save/default operations, and fallback to defaults when stored data cannot be used. |
| VVT / KWP | Configuration and API groundwork; complete operational behavior is still pending. |
| Dual-core execution | CM7 runs engine control and configuration storage. CM4 owns the communication runtime. Both cores exchange requests and parameter data through shared D2 SRAM, using separate paths for parameter publication and external updates. |

## Hardware platform

The configured target is **STM32H745IIT6**, a dual-core Cortex-M7/Cortex-M4 microcontroller. This repository targets a custom ECU board, so peripheral assignments and electrical interfaces are part of the project configuration.

Device integrations include:

| Device | Role |
| --- | --- |
| ST L9966 | Configurable analog/digital input interface. |
| ST L9960 | H-bridge motor control. |
| Infineon TLE6240GP | Low-side output driver. |
| Infineon TLE4729G | Stepper-motor driver. |
| Bosch CJ125 | Wideband lambda sensor interface, with associated heater-control logic. |
| MAX31855 | Thermocouple interface. |
| External QSPI flash | Configuration and calibration storage. |

Start with [AutoECUv2.ioc](AutoECUv2.ioc), [the board pin definitions](CM7/Core/Inc/main.h), and [hardware configuration](ECU/Config/Hardware) when examining or adapting the hardware integration. A port to another board also needs corresponding device configuration, timer/ADC assignments, linker layout, and startup settings.

## Architecture

The ECU application is organized into layers with distinct responsibilities:

| Layer | Responsibility | Source |
| --- | --- | --- |
| Drivers | GPIO, SPI, CAN, RS-422, USB, flash, CRC, timekeeping, input capture, queued output pulses, and ADC acquisition. | [Drivers](ECU/Drivers) |
| Devices | Device-specific protocols, register configuration, and state machines for external ICs. | [Devices](ECU/Devices) |
| Sensors | Physical measurements, conversion, validity handling, and CKP/CMP decoding. | [Sensors](ECU/Sensors) |
| Core / CalcData | Engine state, virtualized parameter sources, lookup tables, and calculated control targets. | [Core](ECU/Core) |
| Timings | Crank-angle event scheduling for ignition, injection, cylinder balance, and knock-sampling windows. | [Timings](ECU/Timings) |
| Modules | Control behavior for throttle, boost, idle-related actuators, and auxiliary outputs. | [Modules](ECU/Modules) |
| Communication | CAN signals, frame routing, diagnostic transport and services, DoIP, lwIP PPPoS, and TunerStudio transport integration. | [Communication](ECU/Communication) |
| MiddleLayer | Initialization, component wiring, callbacks, and execution-loop integration. | [MiddleLayer](ECU/MiddleLayer) |
| Config | Hardware mappings, device settings, sensor definitions, engine parameters, calibration data, and inter-core configuration. | [Config](ECU/Config) |

Sensor and device data feed the engine calculations. Calculated targets are consumed by actuator modules and timing components, while CKP/CMP events provide the synchronization needed for angle-dependent work. The communication layer exposes selected measured and calculated parameters, accepts configured external parameter updates, and handles diagnostic requests.

Execution combines a foreground loop, periodic fast/slow/communication processing, and peripheral callbacks. Timer-backed scheduling handles output events using absolute deadlines. DMA supports acquisition, while MDMA is used for memory copies and transfers into the hardware CRC unit. CRC processing uses aligned word transfers with byte handling for unaligned prefixes and trailing data. The firmware also includes ITCM placement for selected routines, cache-management helpers, and execution-time measurement utilities.

The central integration point is [MiddleLayer](ECU/MiddleLayer). For a new contributor, following its initialization and loop calls is a useful way to understand how the layers interact.

### Runtime parameter virtualization and CalcData

[Common parameter configuration](ECU/Config/Common) provides a unified registry for device, sensor, module, timing, and calculated engine parameters. A parameter ID identifies the entity, type, instance, read/write direction, and parameter index. Runtime values carry a floating-point value and a validity flag.

The CalcData source resolver selects the first valid override in priority order, otherwise retaining the INTERNAL result and its validity:

| Source | Role |
| --- | --- |
| `SIMULATED` | Highest-priority simulation override. |
| `DIAG` | Diagnostic override source. The source infrastructure does not imply that every diagnostic write service is implemented. |
| `EXTERNAL` | Values received from configured external sources, including incoming CAN Signals. |
| `INTERNAL` | Measured or calculated value produced by the ECU. |
| `FINAL` | Resolved value used by consumers and exposed through common parameter lookup. |

CalcData publishes calculated values when they are produced, allowing later calculation stages to consume the resolved value rather than waiting for the next cycle. INTERNAL remains separately available from FINAL. Configured lookup-table output variants are retained when there is no override; an active override supplies the common resolved value to variant consumers.

| CalcData scope | Current parameters |
| --- | --- |
| Global | Total calculated mass airflow, run-up and idle flags, cumulative running time, and current running time. |
| Bank | Calculated manifold air temperature, cylinder cycle charge, mass airflow, idle target RPM deviation, injection mass, and lookup-table outputs such as VE, AFR, ignition, and idle-control targets. |
| Cylinder | Entity type reserved in the common registry; no CalcData-specific cylinder parameters are currently registered. Existing timing and cylinder-balance data remain separate. |

Mass airflow is represented internally in kg/h, manifold temperature in degrees Celsius, and cycle charge and calculated injection mass in mg per cylinder cycle. Global airflow is the sum of active-bank airflow values; its validity depends on the bank results. A global MAF override does not redistribute airflow to individual banks. The calculated injection mass is distinct from the timing-layer injection command, which has its own virtual parameter path.

[Simulation](ECU/Core/CalcData/Core/Src/calcdata_simulation.c) supports individual global and bank parameter overrides through value/enabled entries, in addition to sensor simulation. Disabling a simulated parameter or the global simulation switch clears its simulated validity. Higher-level overrides can affect dependent calculations, such as simulated run-up state affecting engine running-time accumulation. The diagnostic source is available as part of the architecture; a complete external calibration or diagnostic override UI is not implemented.

See [common parameter IDs](ECU/Config/Common/Inc/config_common_types.h), [source resolution](ECU/Core/CalcData/Core/Src/calcdata_virtual.c), [calculation processing](ECU/Core/CalcData/Core/Src/calcdata_proc.c), and [calculated inputs](ECU/Core/CalcData/Inputs/Src/calcdata_inputs_calc.c).

### Dual-core execution and IPC

| Core | Responsibilities |
| --- | --- |
| CM7 | Engine calculations, sensors, actuators, angle-based scheduling, calibration, and persistent QSPI configuration. |
| CM4 | FDCAN, RS-422 UART, USB Device, ISO-TP, Router, Signals, OBD-II / UDS, DoIP, lwIP / PPPoS, and TunerStudio transport processing. |

The two projects build from the same ECU source tree and select core-specific code through `CORE_CM7` and `CORE_CM4`. [IPC](Multicore/Ipc) provides shared-memory, FIFO, buffered transfer, direct transfer, and nonblocking RPC primitives. CM7 uses RPC to configure communication components on CM4, submit selected CAN and ISO-TP operations, and request resets. RS-422, USB, LwIPDrv, DoIP, and TunerStudio are integrated with inter-core communication configuration and reset handlers. RPC responses can carry both an operation result and data. [Global configuration IPC](ECU/Config/Global/Src/config_global_ipc.c) provides metadata and offset-based reads/writes of configuration data across cores; these RAM operations are distinct from persistent flash save operations.

CM7 owns all five runtime parameter sources and publishes their layout and value pools in shared D2 SRAM. Startup waits for the initial MDMA copy to complete, with a CPU copy as fallback on error. Periodic MDMA copies refresh all five source pools, including EXTERNAL and FINAL. OBD-II and outgoing Signals use FINAL values from the CM4-visible mirror. Periodic publication can overlap CM4 reads, so readers may observe mixed updates; the mirror is not an atomic snapshot.

Incoming Signals use a separate write-back path. CM4 sends an `ecu_config_parameter_id_t` and an `ecu_core_runtime_value_ctx_t` (value and validity) through IPC FIFO instance 1 in the CM4-to-CM7 direction. `ecu_config_common_external_read()` drains the entries present at the start of processing before the slow CalcData cycle, updating the CM7-owned EXTERNAL source. The same setter writes directly to local EXTERNAL values on CM7. Invalidations are sent explicitly rather than encoded as floating-point sentinels. This separates incoming writes from the MDMA mirror, so publication cannot overwrite queued updates.

FIFO writes are nonblocking. A normal incoming update can be dropped if the FIFO is full; later frames may refresh it. Signals timeout invalidation is retried, and reset/reconfiguration checks invalidation results before discarding bindings. Sustained load, overflow recovery, and timing impact still require regression and bench validation.

#### IPC memory configuration

Shared layout types and capacities are centralized in [IPC configuration headers](ECU/Config/Ipc/Inc). FIFO, Buffer, and RPC sizes are independently configurable for each instance and direction, while both endpoints use the same layout type for their channel.

| Component | CM7 → CM4 | CM4 → CM7 |
| --- | --- | --- |
| [FIFO](ECU/Config/Ipc/Inc/config_ipc_fifo.h), instance 1 | 128 words; unused | 128 external parameter entries; EXTERNAL updates |
| FIFO, instance 2 | 128 words; unused | 128 words; unused |
| [Buffer](ECU/Config/Ipc/Inc/config_ipc_buffer.h), instances 1 and 2 | 16 KiB and 64 descriptors each; unused | 16 KiB and 64 descriptors each; unused |
| [RPC](ECU/Config/Ipc/Inc/config_ipc_rpc.h), instance 1 | 8 KiB; communication control/data | 8 KiB; global configuration access |
| [Transfer](ECU/Config/Ipc/Inc/config_ipc_transfer.h), instances 1 and 2 | Shared headers; caller-provided data memory | Shared headers; caller-provided data memory |

FIFO counts are allocated slots, with one slot reserved by the ring-buffer implementation. The EXTERNAL FIFO therefore has 127 usable entries; each entry occupies 12 bytes on the target ABI.

[Shared Memory](ECU/Config/Ipc/Inc/config_ipc_sharedmemory.h) is common to both cores: instance 1 allocates 48 KiB for the runtime parameter mirror, and instance 2 allocates 1 KiB and is currently unused. Compile-time and initialization checks cover the common parameter mirror capacity and source layout. Both cores must be built from matching IPC definitions and flashed together; changes to channel sizes should be checked against both linker maps and the shared D2 SRAM budget.

### Output scheduling

[QueuedPulses](ECU/Drivers/QueuedPulses) stores absolute output-event timestamps and inserts events in chronological order. Ignition and injection timing use this layer to schedule pulses, with a per-output reset path for invalid timing inputs.

Late-pulse behavior is selected by policy: **keep end** preserves the requested end time and can shorten the pulse; **keep width** preserves its duration when the start must move. Pulse insertion handles available gaps and existing output activity, including requests that arrive out of timestamp order. Scheduling also checks minimum pulse duration and the representable timer horizon.

Injection timing includes a phase-aware handover from semi-sequential to sequential operation when camshaft synchronization becomes available. Switching modes is coordinated per cylinder rather than applied blindly to every pending event.

## Communication

### CAN and diagnostics

The CAN path separates frame I/O, signal encoding, routing, ISO-TP transport, and diagnostic services.

| Component | Current behavior |
| --- | --- |
| [CAN driver](ECU/Drivers/Can) | Classic CAN / CAN FD frame formats, standard/extended identifiers, DLC conversion and validation, configurable nominal/data bitrates, and bit-rate switching. |
| [Signals](ECU/Communication/Signals) | Configurable incoming/outgoing signal definitions, scaling, bit layout, counters, CRC, and frame payloads up to 64 bytes for CAN FD. Incoming common parameter updates and timeout invalidations use EXTERNAL; outgoing signals use FINAL. |
| [Router](ECU/Communication/Router) | Incoming signal callbacks, outgoing signal dispatch, diagnostic message routing, and matching by configured frame format. |
| [ISO-TP](ECU/Communication/ISOTP) | Single Frame and segmented TX/RX, flow control, block size, separation time, sequence checking, timeouts, and error counters. |
| [OBD-II](ECU/Communication/OBD2) / [UDS](ECU/Communication/UDS) | Selected diagnostic services above the transport layer; service coverage remains partial. |

Classic CAN uses payload lengths up to 8 bytes. CAN FD additionally supports 12, 16, 20, 24, 32, 48, and 64 bytes; the driver provides helpers to validate or select a legal frame length. CAN FD support must be enabled in the CAN configuration, and signal, route, and ISO-TP frame formats must match the intended connection.

ISO-TP implements the CAN FD extended Single Frame length field and the extended First Frame length field on both TX and RX paths. **Extended First Frame encoding does not currently mean arbitrary-size transfers:** `ISOTP_PAYLOAD_LEN_MAX` is still **1024 bytes**. Oversized incoming transfers follow the receive-overflow path.

The current default CAN configuration enables CAN FD support with a **500 kbit/s nominal bitrate** and **1 Mbit/s data bitrate**. ISO-TP defaults still select **Classic CAN**. These are separate settings; enabling CAN FD at the controller does not switch every diagnostic connection to CAN FD. See [CAN configuration](ECU/Config/Communication/Src/config_can.c), [ISO-TP configuration](ECU/Config/Communication/Src/config_isotp.c), and [routing configuration](ECU/Config/Communication/Src/config_router.c).

OBD-II Mode 01 common linkage can read both measured and calculated FINAL parameters. By default, PID `0x0F` reports the calculated manifold air temperature for bank 1, and PID `0x10` reports total calculated mass airflow. MAF uses the Mode 01 gain `0.01f * 3.6f` to encode the internal kg/h value in units of 0.01 g/s, including when linked to a physical MAF source. Invalid common-linked values are omitted for PIDs without a validity prefix; prefixed PIDs mark unavailable fields and encode their data as zero. See [OBD-II configuration](ECU/Config/Communication/Src/config_obd2.c) and [Mode 01 setup](ECU/Communication/OBD2/Src/obd2.c).

KWP integration remains groundwork.

### RS-422, USB, and PPPoS

| Component | Current behavior |
| --- | --- |
| [RS-422 driver](ECU/Drivers/Rs422) | Full-duplex USART1, 4096-byte circular DMA RX buffer, zero-copy receive spans, overrun detection, and 8192-byte buffered DMA TX. |
| [USB driver](ECU/Drivers/Usb) | USB Full Speed, independent WinUSB and VCP RX/TX rings, nonblocking I/O, and runtime-selectable USB class modes. |
| [USB static library](usbd-static) | ST USB Device Core, CDC and WinUSB classes, composite dispatch, registered interface callbacks, and a registered bus-event interface. |
| [LwIPDrv](ECU/Communication/LwIPDrv) | PPPoS server, transport arbitration, connection lifecycle and handover state machines, and service polling on CM4. |
| [lwIP options](lwip-static/Inc/lwipopts.h) | Bare-metal operation (`NO_SYS=1`), IPv4, raw TCP and UDP APIs, fixed-size memory pools, PPP MRU 480 and TCP MSS 440 bytes. Sockets, netconn, ARP, and Ethernet are disabled. |

The default serial bitrate is **3 Mbaud**. Each USB data interface has a 1024-byte RX ring, a 2048-byte TX ring, a 64-byte RX packet, and a 256-byte TX staging buffer. LwIPDrv consumes receive spans of up to 256 bytes per transport per foreground iteration; these spans are processing chunks, not PPP frame limits.

The ECU uses **10.77.0.2** and offers **10.77.0.1** to its PPP peer. LCP echo is enabled by default with a one-second interval and a failure threshold of three. The bundled lwIP can answer the Windows Direct Cable `CLIENT` preamble with `CLIENTSERVER` when `PPPOS_CLIENTSERVER_SUPPORT=1`; it also accepts standard PPP framing.

After PPP negotiation, `ping 10.77.0.2` checks IPv4 connectivity. WinUSB carries the PPP byte stream over vendor-specific bulk endpoints rather than presenting a virtual Ethernet adapter. MS OS 2.0 descriptors support automatic WinUSB driver binding on compatible Windows versions.

#### USB modes

| Mode | VID:PID |
| --- | --- |
| Composite WinUSB + CDC | `0483:5743` |
| WinUSB only | `0483:5744` |
| CDC VCP only | `0483:5745` |

The default USB configuration enables both interfaces. Class and bus-event callback tables are registered explicitly, keeping the application USB driver separate from the low-level library. USB reset and disconnect invalidate USB transport sessions. With VBUS sensing disabled, USB suspend is also treated as transport loss and triggers recovery through the USB state machine. A real suspend cannot be reliably distinguished from cable removal in this configuration.

VCP sessions are tracked through CDC DTR changes or the first received data packet for clients that do not assert DTR. Closing a port without DTR signaling cannot be reliably detected by CDC alone.

#### Default transport assignment

| Transport | PPPoS | Direct TunerStudio |
| --- | --- | --- |
| RS-422 | Enabled | Disabled |
| WinUSB | Enabled | Not applicable |
| CDC VCP | Disabled | Enabled |

PPPoS uses one active transport at a time. The arbiter selects the owner when the link becomes active; during negotiation, bytes may arrive from more than one enabled transport. Direct TunerStudio reserves its configured serial transport, so that port is not simultaneously used by PPP. Transport handover waits for PPP release and TX drain, discards stale RX data, and has a 500 ms TX recovery timeout. A stalled VCP endpoint can require reconnecting the whole USB device, including WinUSB.

USB session loss closes PPP and its associated IP services when the affected interface owns the link. The independent RS-422 PPP path is not intentionally reset by USB disconnect.

See [RS-422 configuration](ECU/Config/Communication/Src/config_rs422.c), [USB configuration](ECU/Config/Communication/Src/config_usb.c), [LwIPDrv configuration](ECU/Config/Communication/Src/config_lwipdrv.c), and [TunerStudio configuration](ECU/Config/Communication/Src/config_tunerstudio.c). These are firmware defaults; saved ECU configuration can override them.

### Diagnostics over IP (DoIP)

[DoIP](ECU/Communication/DoIP) runs on the established PPP IPv4 link using TCP and UDP. The default TCP/UDP port is **13400**, protocol version is `0x02`, and ECU logical address is `0x1000`. The implementation supports vehicle identification and announcements, routing activation, alive checks, diagnostic acknowledgments, and diagnostic message routing to the existing OBD-II / UDS service handlers.

The default configuration supports up to eight TCP diagnostic connections and a 1024-byte diagnostic payload. Vehicle announcements use a one-second period with no configured count limit. TCP adapters implement receive backpressure and bounded half-close handling to allow outstanding diagnostic responses to drain. DoIP sessions are reset when their PPP transport is lost.

See [DoIP configuration](ECU/Config/Communication/Src/config_doip.c) and [DoIP Router integration](ECU/Communication/Router/Src/router_doip.c). This is an implemented transport and diagnostic path, not a claim of complete ISO 13400 or UDS conformance.

### TunerStudio integration (in development)

Integration with [TunerStudio](https://www.tunerstudio.com/) is an additional tuning and calibration development direction for AutoECUv2.

The [TunerStudio component](ECU/Communication/TunerStudio) provides TCP/IP, direct RS-422, and direct CDC VCP transports on CM4, with versioned configuration and inter-core configuration/reset RPC. TCP uses the established PPP link and defaults to port 2000. Direct serial transports do not require PPP and reserve the selected physical port. The arbiter routes replies to the originating transport. The dedicated protocol module (`tunerstudio_protocol.c`) currently echoes raw bytes for transport testing; it does not yet implement TunerStudio packet framing or commands.

Planned functionality includes:

- ECU identification and a TunerStudio-compatible request/reply protocol over direct RS-422 and TCP/IP.
- ECU Definition (`.ini`) files describing configuration parameters, calibration tables, axes, units, and data types, with generation from firmware metadata where practical.
- Live engine parameters, dashboard channels, and data logging using the existing runtime parameter infrastructure.
- Reading and editing configuration values, curves, and calibration maps, with controlled application and persistent storage through CM7.
- Integration of selected ECU calibration and diagnostic routines.

TunerStudio compatibility is a development goal, not a currently supported or validated tuning workflow. The existing ECU configuration and diagnostic interfaces will remain independent of this integration.

## Repository layout

| Path | Contents |
| --- | --- |
| [ECU](ECU) | Shared ECU source tree and configuration for both cores. |
| [CM7/Core](CM7/Core) | CM7 startup, interrupt handlers, board initialization, and HAL integration. |
| [CM4](CM4) | CM4 project, startup, peripheral initialization, and interrupt handlers. |
| [Common](Common) | Shared project support code. |
| [Drivers](Drivers) | Bundled STM32 HAL and CMSIS dependencies. |
| [Middlewares](Middlewares) | Bundled middleware dependencies, including the lwIP source. |
| [lwip-static](lwip-static) | STM32CubeIDE project and options for the CM4 static lwIP library. |
| [usbd-static](usbd-static) | CM4 static USB Device library project, including WinUSB, CDC, composite dispatch, and USB bus interface declarations. |
| [Scripts](Scripts) | Shared CubeIDE launch configurations and Windows external flashing scripts; see [script documentation](Scripts/README.md). |
| [Multicore](Multicore) | Inter-core boot synchronization and IPC primitives. |
| [Math](Math) | Shared numerical routines. |
| [AutoECUv2.ioc](AutoECUv2.ioc) | STM32CubeMX peripheral and project configuration. |
| [LICENSE](LICENSE) | Project license. |

## Getting started

### Prerequisites

- Git.
- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), including its ARM GCC toolchain.
- A compatible board and ST-LINK debug probe for on-target work.
- Optional: [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) CLI and Windows PowerShell 5.1 for external flashing.

The committed CubeMX configuration records **STM32CubeMX 6.8.1** and **STM32Cube FW_H7 V1.11.1**. These identify the configuration baseline; they are not a claim that every newer toolchain combination has been tested. HAL, CMSIS, and middleware sources are included in the repository.

### Clone and import

```sh
git clone https://github.com/VHEMaster/AutoECUv2.git
cd AutoECUv2
```

1. Open STM32CubeIDE and choose **File → Import → General → Existing Projects into Workspace**.
2. Select the repository root and import `AutoECUv2_CM7`, `AutoECUv2_CM4`, `lwip-static_CM4`, and `usbd-static_CM4`.
3. Keep the repository directory structure intact. Project resources reference shared directories including `ECU`, `Common`, `Drivers`, and `Multicore`.
4. Activate `Build_Debug` in all four projects. Build `lwip-static_CM4` and `usbd-static_CM4` first, then build `AutoECUv2_CM4` and `AutoECUv2_CM7` from the same revision.

The static library projects produce `liblwip-static_CM4.a` and `libusbd-static_CM4.a`. CM4 links both archives from their matching build-configuration directories. CM4 and CM7 produce separate ELF images.

Build settings are maintained in the committed STM32CubeIDE project files. The repository does not currently provide a standalone CMake or Make-based build entry point.

### Debug on hardware

Use the STM32CubeIDE debugger with a probe supported by your board. Check the target, reset behavior, flash addresses, and core selection against the board setup and committed linker/startup files. Program both images from the same revision. The cores synchronize startup through HSEM, and CM7 waits for the CM4 startup flag before starting its periodic processing.

The shared launch configurations in [Scripts](Scripts) include individual CM7 and CM4 configurations and the `AutoEcuV2_DualCore Debug` Launch Group for dual-core debugging. The `DONOTUSE` configurations are group members rather than standalone entry points. Review probe selection and reset settings for your hardware before launching.

For external flashing of either core or both cores using STM32CubeProgrammer CLI, see [Scripts/README.md](Scripts/README.md).

Opening the `.ioc` file is useful for inspecting peripheral configuration. Treat code regeneration as a separate change and review its diff before accepting changes to initialization or project settings.

## Configuration and calibration

Configuration is split by responsibility rather than kept in a single monolithic file:

| Configuration area | What to examine |
| --- | --- |
| [Hardware](ECU/Config/Hardware) and [Devices](ECU/Config/Devices) | Physical channels, external devices, and board-specific mappings. |
| [Sensors](ECU/Config/Sensors) | Sensor instances, conversions, and measurement configuration. |
| [Timings](ECU/Config/Timings) | Engine synchronization and ignition/injection timing configuration. |
| [Modules](ECU/Config/Modules) | Actuator and control-module settings. |
| [Calibration](ECU/Config/Calibration) | Engine calibration values and lookup tables. |
| [Communication](ECU/Config/Communication) | Signal definitions and communication configuration. |
| [Common](ECU/Config/Common) | Runtime parameter registry, parameter IDs, source storage, and inter-core parameter access. |
| [Ipc](ECU/Config/Ipc) | Shared channel layouts, per-instance/direction capacities, and IPC component initialization. |
| [Global](ECU/Config/Global), [Versioned](ECU/Config/Versioned), and [Flash](ECU/Config/Flash) | Configuration structures, stored-data layout, and persistence integration. |

The persistence layer stores configuration sections in two flash copies and checks section metadata and payload CRCs when loading. Its state machines cover loading, saving, restoring defaults, asynchronous transfers, and error/timeout handling. A failed load can fall back to the section's default configuration.

Configuration staging and CRC work use MDMA. CRC transfers handle unaligned addresses and lengths that are not multiples of a word, and the QSPI transfer path supports requests larger than 64 KiB. Review buffer placement, cache handling, and transfer sizes when changing configuration storage.

Defaults are a development starting point and need to match the actual engine, sensors, injectors, actuators, and board. When changing a persistent structure, review its version, size, storage layout, and initialization path together.

## Contributing

Bug reports, hardware-porting notes, focused fixes, and improvements to testing or documentation are welcome through [GitHub issues](https://github.com/VHEMaster/AutoECUv2/issues) and pull requests.

A useful bug report includes:

- The commit and build configuration used.
- Board revision, relevant wiring, and engine/device configuration.
- Steps to reproduce, expected behavior, and observed behavior.
- Logs, traces, register values, or scope captures when available.

For code changes, keep the responsibility in the appropriate layer and explain timing, interrupt, DMA, or persistent-data implications where relevant. State how the change was checked: compilation, host-side reproduction, bench measurement, or engine testing. These checks provide different evidence and should be identified separately.

Changes to timing and control paths benefit especially from measurements of event ordering, latency, synchronization loss/recovery, and output behavior. Changes to flash formats or communication packing should include concrete input/output examples and boundary cases.

## Development directions

Areas for further work include:

- Stronger regression coverage for synchronization, output scheduling, configuration validation, and recovery paths.
- DSP processing of knock-window samples, including filtering and frequency-domain analysis.
- Completion of VVT control and additional diagnostic services.
- DoIP conformance, interoperability, and throughput testing across RS-422, WinUSB, and VCP; USB disconnect/reconnect and transport handover regression coverage.
- Implementation of the TunerStudio protocol and ECU Definition generation for configuration, calibration, live monitoring, and data logging.
- Broader interoperability and regression testing of Classic CAN / CAN FD, signal routing, and ISO-TP boundary cases.
- Larger ISO-TP payload buffers and API/storage changes if transfers beyond the current 1024-byte limit are needed.
- Development of KWP support beyond the current API groundwork.
- Measured optimization of periodic routines and clearer execution-time budgets.
- Regression and on-target validation of CalcData source priority, simulation, output variants, and external parameter invalidation.
- Coherent publication of runtime parameters to CM4, EXTERNAL FIFO saturation/recovery testing, and IPC layout verification across asymmetric channel configurations.

These are development directions, not a release schedule. Current implementation details and open work are reflected in the source and issue tracker.

## License

Project-owned AutoECUv2 material is licensed under the **GNU General Public License, version 3 only (GPL-3.0-only)**, with the attribution term and limited linking exceptions described in [LICENSING.md](LICENSING.md). See [LICENSE](LICENSE) for the GNU GPLv3 text and [NOTICE](NOTICE) for project attribution.

Bundled and adapted third-party components retain their respective license terms. See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for the component inventory and outstanding licensing checks. The proposed migration is subject to confirmation of relicensing rights and applicable ST package terms.

Maintained by [VHEMaster](https://github.com/VHEMaster).
