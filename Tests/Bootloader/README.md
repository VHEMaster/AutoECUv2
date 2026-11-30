# Bootloader integration status

This development branch is not a flashable bootloader yet.

The internal flash layout is defined in `ECU/Common/Inc/bootloader_layout.h`.
Application linker scripts and script ELF range checks intentionally remain
unchanged until resident CM7_BL startup and handoff are implemented.

Implemented components:

- ECU-wide default/extended diagnostic session and TesterPresent on the communication core.
- UDS programming transaction state machine, owner arbitration, erase polling,
  download, transfer, readback accounting and completion callback.
- STM32H745 internal flash backend (bank 1 sectors 2–7, bank 2 sectors 0–7).
- ST-LINK flashing scripts set BCM4=0 and BCM7=1.
- UDS programming service dispatch, per-connection DoIP owner identity,
  physical addressing checks, periodic ResponsePending and final erase response.
- QSPI application validity marker at offset 0x7FE000, with reservation checks
  against the mirrored configuration layout.
- Session transition callbacks and deferred transition after transport response
  drain (TCP acknowledgment or ISO-TP/CAN transmission completion).
- Bootloader-specific default RS-422, CAN/FD, ISO-TP, Router and PPPoS settings.

Remaining integration:

- CM7_BL Eclipse project, CM7 versions of the static libraries, RAM execution
  including vector table, HAL, IRQs, constants and the communication runtime.
- Local communication ownership on CM7 instead of the application CM7-to-CM4 RPC path.
- Boot request/reset handoff, register transition callbacks, initialize the
  flash/programming/validity backends, and select application or recovery on reset.
- Expose global session state to application CM7 if needed by engine control.
- Update application linker, startup/VTOR and external flashing target ranges
  together with the resident loader. Do not flash a relocated application alone.
- Validate simultaneous Classic CAN/FD routing and all supported diagnostic transports.
  KWP remains pending until its transport implementation exists.

The companion PpposNet-Managed archive includes Uds.Managed and
PpposNet.BootloaderTest for serial PPPoS/DoIP programming and readback.
It is distributed separately from this repository.

The host tests exercise the programming FSM using fake flash callbacks:

```sh
sh Tests/Bootloader/run.sh
```

They do not validate hardware erase, ECC, RAM execution, transport integration or
power loss. The complete firmware build and on-target checks are still required.
