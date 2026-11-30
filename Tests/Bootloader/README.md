# Bootloader integration status

This development branch is not a flashable bootloader yet.

The internal flash layout is defined in `ECU/Common/Inc/bootloader_layout.h`.
The application linker scripts and script ELF range checks intentionally remain
unchanged until the resident CM7_BL startup and handoff are implemented.

Implemented components:

- ECU-wide default/extended diagnostic session and TesterPresent on the communication core.
- UDS programming transaction state machine, owner arbitration, erase polling,
  download, transfer, readback accounting and completion callback.
- STM32H745 internal flash backend (bank 1 sectors 2–7, bank 2 sectors 0–7).
- ST-LINK flashing scripts set BCM4=0 and BCM7=1.

Remaining integration:

- CM7_BL Eclipse project, CM7 versions of the static libraries, RAM execution
  including vector table, HAL, IRQs, constants and the communication runtime.
- Boot request/reset handoff and persistent application validity. The QSPI layout
  currently has an unallocated final block (block 35) in each configuration copy.
  A dedicated 8 KiB sector at offset 0x7FE000 is a candidate; reserve it explicitly
  and implement erase-before-application-erase and write/verify-on-completion.
- Hook the programming services into UDS/Router, using a stable owner identity per
  diagnostic connection (not just the DoIP UDS instance). Track ResponsePending and
  final response delivery before reset.
- Configure fixed diagnostic CAN/FD, RS-422, USB and DoIP; KWP remains pending
  until its transport implementation exists.
- Update application linker, startup/VTOR and external flashing target ranges
  together with the resident loader. Do not flash a relocated application alone.
- Integrate the PpposNet-Managed PC test tool.

The host tests exercise the programming FSM using fake flash callbacks:

```sh
sh Tests/Bootloader/run.sh
```

They do not validate hardware erase, ECC, RAM execution, transport integration or
power loss. The complete firmware build and on-target checks are still required.
