# Bootloader integration status

Source integration is present; the firmware has not yet been compiled or tested on target.
Do not flash or merge before validating the complete ARM build and hardware behavior.

- CM7_BL Eclipse project, Cortex-M7 LwIP and USB library targets.
- Resident 256 KiB loader, application CM7 relocated to 0x08040000, CM4 unchanged.
- RAM runtime and vector table, flash-resident reset stub.
- Shared diagnostic communication drivers, bootloader defaults and local configuration.
- Reset handoff using RTC backup registers; QSPI validity marker at 0x7FE000.
- UDS download, erase, transfer, readback, session transition and owner arbitration.
- ST-LINK script range checks and dedicated loader installation target.

The loader keeps the runtime in AXI SRAM, DMA buffers in SRAM D2, a 16 KiB
stack in DTCM and two DoIP connections. Erase is bounded by a 30-second
per-bank watchdog and a one-second QSPI marker operation timeout. Session handoff
uses explicit transport response tokens and a shared 32-bit session state.

Remaining validation: ARM linking and flash/RAM size, startup and reset flags,
CM4 hold/release, QSPI validity and power loss, cache/DMA behavior, session ownership,
CAN/FD, PPPoS, DoIP, USB, response delivery before reset, and full PC-tool tests.
KWP transport remains unimplemented. A blank validity record requires initial
application programming through UDS. No signature or full-image integrity check is implemented.

The companion PpposNet-Managed archive contains Uds.Managed and PpposNet.BootloaderTest.

Host programming FSM tests:
```sh
sh Tests/Bootloader/run.sh
```

