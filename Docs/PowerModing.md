# Power shutdown strategies

## Implementation plan

1. Keep the existing PowerModing rundown and user requests as the shutdown authority. Add the strategy selector to the current calibration structure.
2. Make IgnPower retain the ECU supply until physical shutdown is accepted in the two-relay circuit. In the retained-power circuit, switch the ignition loads off after actuator rundown and confirm completion of the relay driver's SPI transaction.
3. Add a configurable FDCAN wake filter, preserving the normal filters, callbacks and first received wake frame.
4. Coordinate CM7 and CM4 before CPU sleep. Suspend normal application loops, retain the required peripheral clocks, and maintain the existing ignition input through short SPI polling cycles.
5. Restore both cores on CAN or ignition wake. Recheck late PowerModing requests and test cancellation, startup, pending SPI/CAN transfers and hardware error paths.

All five steps are implemented. Both firmware images must be built from the same revision because the calibration, CAN configuration and shared handshake changed together.

## Strategy selection

`ecu_config_powermoding_t.shutdown_strategy` selects the wiring strategy. The existing v1 configuration is extended; there is no additional configuration version or old-layout conversion.

| Value | Relay role | Final shutdown |
| --- | --- | --- |
| `POWERMODING_SHUTDOWN_RELAY` | ECU self-hold relay, parallel to the key-controlled supply relay | Release self-hold after PowerModing accepts physical shutdown; the ECU loses power |
| `POWERMODING_SHUTDOWN_SLEEP` | Supply for ignition loads, stepper driver, L9960 and the switched IGN circuit | Switch loads off; keep the MCU, CAN transceiver and ignition sensing powered; put both CPU cores into Sleep |

The default is `POWERMODING_SHUTDOWN_RELAY`. The configured IgnPower relay output and input polarity remain applicable to both strategies. The firmware does not change the physical relay circuit.

The current board defaults use `ECU_OUT_PORT1_PIN16` through TLE6240 for the relay and `ECU_IN_PORT2_PIN15` through L9966 for the ignition input.

### Two-relay self-hold

The key-controlled relay supplies the ECU during startup. Once IgnPower is initialized, the ECU asserts its self-hold relay, including during `AWAKE` and the final `SHUTDOWN` acceptance delay.

After key-off, the existing sequence remains responsible for completing engine rundown, actuator parking and outstanding work:

`IGN_RUNDOWN` -> `IGN_INHIBITED` -> `AWAKE` -> `SHUTDOWN`.

Timings, ETC and Stepper retain their existing PowerModing requests. Flash/QSPI locks request `AWAKE`, so active work prevents final shutdown. The physical shutdown hook rereads current requests inside a critical section. A new non-ignored request above `SHUTDOWN` cancels its permission after publishing the request, including when the request value was already present.

IgnPower releases self-hold only when that final permission is valid and its ignition input is inactive. Existing explicit output overrides and explicit module reset operations retain their existing semantics.

### Retained MCU power

The ignition relay stays on through `IGN_INHIBITED`, allowing ETC and Stepper to finish their existing parking sequence. It is off in `AWAKE`; Flash can still finish using the retained MCU supply. Sleep starts only after the final `SHUTDOWN` permission and confirmation that the relay output has settled.

For a TLE6240 output, completion requires an idle device FSM, no pending output update, no active SPI transaction, matching commanded/sent output values and successful SPI communication. A cached GPIO value alone is insufficient. This confirms delivery to the output driver; it is not mechanical relay-contact feedback.

CM7 then requests a new sleep cycle in shared memory. CM4 installs the wake filter and acknowledges readiness. Both cores suspend normal application loops and execute `WFI`. Generation and active/cancel state are published in one atomic word; acknowledgments from an earlier cycle cannot complete a later cycle.

Preparation is limited to 500 ms. Pending CAN traffic or a preparation failure returns the ECU to `AWAKE` instead of indefinitely suppressing its normal loops. If CAN restoration fails, the engine core is released and restoration is retried every 20 ms. CAN operations remain isolated while its saved state has not been restored; a terminal peripheral fault may require a controller restart.

## CPU sleep and ignition wake

This implementation uses **CSleep**, with `SLEEPDEEP` clear. It retains PLL2 and the FDCAN kernel clock so the MCU can receive and filter complete CAN identifiers. It does not enter system Stop or Standby and does not power down L9966.

Normal fast/slow/communication callbacks and SysTick interrupts are suspended. TIM5 remains the elapsed-time source. TIM6 provides maintenance ticks; SPI completion, CAN, selected external interrupts and the existing cross-core SEV interrupts remain available. Timer and interrupt settings are restored on exit.

The default ignition input is behind SPI rather than connected directly to an STM32 wake pin. During Sleep, CM7 advances the existing L9966/SPI state machines in short bursts and samples IgnPower after each burst. A burst is limited to 2 ms so a repeated SPI error does not keep the core running continuously. Device FSM state is retained for the next tick.

With the default period, the input is sampled approximately every 20 ms, with additional SPI, debounce and existing PowerModing transition delays. The maintenance tick is not an ignition-on event: normal application operation resumes when IgnPower accepts an active input or another accepted wake/request cancels shutdown.

A direct GPIO can still be selected as the IgnPower input through the existing configuration. A separate event-only wake input and L9966's own hardware sleep/wake sequence are outside this implementation. The current retained-power wiring must keep the CAN transceiver and the circuitry needed to sense ignition supplied.

No board current figure is assumed. CPU Sleep with retained peripheral clocks and periodic input polling consumes more than a fully stopped MCU; actual consumption and wake latency require measurement on the board.

## CAN wake configuration

Each `can_config_t` now contains:

```c
.wakeup = {
    .enabled = false,
    .id = 0u,
    .mask = 0x7FFu,
},
```

CAN wake is disabled by default because no application wake identifier has been assigned. Select `POWERMODING_SHUTDOWN_SLEEP` and enable this filter to use CAN wake. The CAN instance itself must also be configured and enabled.

For example, an exact standard data-frame match on **example ID `0x123`** is:

```c
.wakeup = {
    .enabled = true,
    .id = 0x123u,
    .mask = 0x7FFu,
},
```

For an exact extended identifier, use `CAN_MESSAGE_EXTENDED_ID_FLAG | id` and mask `0x1FFFFFFFu`. A mask bit of one requires the corresponding identifier bit to match; zero ignores that bit. Standard and extended frame types are distinguished independently of the identifier mask. Remote frames are rejected. Matching data frames can be Classic CAN or CAN FD according to the normal controller configuration; payload bytes and DLC are not part of this wake filter.

While asleep, only the wake filter is active. Nonmatching frames are rejected by FDCAN hardware. With wake disabled, all CAN frames are rejected during Sleep and ignition remains the available configured wake path.

The first matching frame wakes CM4, which notifies CM7. CM7 requests `AWAKE` through `POWERMODING_USER_WAKEUP`. Normal FDCAN filters and callbacks are restored, and the first wake frame is delivered once, before subsequent received frames. A CAN wake alone leaves the ignition relay off. IgnPower requests `IGNITION` when the key input becomes active.

Filter replacement briefly enters FDCAN initialization mode. Already accepted FIFO frames are checked before setting CCE, which would reset FIFO status. Pending RX/TX work postpones the transition. There is still a reception gap during initialization and bus resynchronization; uninterrupted reception during filter replacement is not guaranteed.

## Timing parameters

| PowerModing field | Default | Meaning |
| --- | --- | --- |
| `shutdown_state_phy_accept_time` | 200 ms | Existing delay after entering `SHUTDOWN` before physical permission |
| `sleep_poll_period` | 20 ms | Input/watchdog maintenance period; accepted range is greater than zero and at most 20 ms |
| `wakeup_hold_time` | 5 s | Duration of the `WAKEUP` user's `AWAKE` request; greater than zero and at most `TIME_TIMEBASE_MASK / 2` to leave room for timer wraparound |

Existing mode-to-mode debounce times still apply. The hold starts when a wake event is accepted; ordinary CAN traffic after resume does not refresh it. Protocol users can request `AWAKE` to keep the ECU awake beyond this interval. The `WAKEUP` request is released on expiry without overwriting any other user's request.

Configuration is validated after the startup DEFAULT/READ stage, before device/module initialization. PowerModing itself is initialized earlier so Flash requests are retained during loading. The physical-permission getter also checks the new fields, covering in-place runtime calibration updates that bypass the setter.

The existing startup FSM currently calls `ECU_CONFIG_OP_DEFAULT` for all configuration and has a TODO to use `ECU_CONFIG_OP_READ`. This change preserves that development setting. Selecting a runtime calibration and saving it does not by itself change that existing startup policy; the compiled defaults are applied again at boot while that TODO remains.

## Source map

| Area | Source |
| --- | --- |
| Strategy and timing fields | `ECU/Config/Versioned/Calibration/Inc/versioned_powermoding.h` |
| PowerModing defaults | `ECU/Config/Calibration/Misc/Src/config_powermoding.c` |
| Relay policy and completion | `ECU/Modules/IgnPower/Src/ignpower.c` |
| Two-core coordination | `ECU/PowerModing/Src/powermoding_sleep.c` |
| CPU/timer/IRQ sleep handling | `ECU/Config/Hardware/Src/config_hw.c` |
| CAN filter, FIFO preservation and replay | `ECU/Drivers/Can/Src/can.c`, `can_private.c` |
| Application-loop suspension | `ECU/MiddleLayer/Src/middlelayer.c` |
| Configuration activation after loading | `ECU/Core/Core/Src/core_init_fsm.c` |

## Validation

Host checks compile the actual changed source with the project's STM32 headers and the CM7/CM4 Debug/Release preprocessor settings. Separate executable tests run real PowerModing, IgnPower, TLE6240, CAN and boot/coordinator code with modeled hardware, IPC and time boundaries at `-Og` and `-Ofast`.

Covered scenarios include self-hold through Flash work, request-publication preemption, physical acceptance delay, output SPI completion, startup before calibration loading, invalid runtime fields, CAN identifier/mask/type filtering, pending FIFO frames before CCE, wake-frame replay order, bounded INIT acknowledgment, two-core publication/cancellation races, late wake, input polling budget and CAN restoration failure/retry. Register-model tests cover timer/NVIC/SysTick restoration and WFI/SEV call boundaries on both cores.

These checks are not an ARM firmware build or a board test. Final board validation should confirm both-core startup, the two relay circuits, parking before relay release, key wake, matching/nonmatching CAN frames, repeated sleep/wake, and measured current/latency. No ARM toolchain or attached ECU was available in the implementation environment.

## Hardware references

- [ST AN5557, STM32H745/755 and STM32H747/757 dual-core architecture](https://www.st.com/resource/en/application_note/an5557-stm32h745755-and-stm32h747757-lines-dualcore-architecture-stmicroelectronics.pdf), section 2.3: peripheral allocation and low-power clock enables.
- [ST AN5215, advanced power management](https://www.st.com/resource/en/application_note/an5215-stm32h747757-advanced-power-management-stmicroelectronics.pdf), sections 2.3 and 2.4: CSleep clocks and interrupt wake behavior for the related dual-core architecture.
- [ST AN5617, inter-processor communications](https://www.st.com/resource/en/application_note/dm00771441-stm32h745755-and-stm32h747757-lines-interprocessor-communications-stmicroelectronics.pdf), sections 2.2.2 and 3.3.2: cross-core notification and SEV interrupts.
- [Bosch M_CAN User's Manual 3.3.1](https://www.bosch-semiconductors.com/media/ip_modules/pdf_2/m_can/mcan_users_manual_v331.pdf), section 3.1.1: initialization and FIFO-status reset when setting CCE.
- Bundled `Drivers/STM32H7xx_HAL_Driver/Src/stm32h7xx_hal_fdcan.c`: Stop uses bounded counters, rather than SysTick-based waits, on the sleep transition path.
