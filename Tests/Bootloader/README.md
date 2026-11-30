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
per-bank watchdog and a one-second QSPI operation timeout. Session handoff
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

## QSPI programming (Programming Session, physical addressing)

The QSPI address space is 0x90000000–0x907FFFFF (8 MiB).
0x907FE000–0x907FFFFF is reserved for the application validity record and
can be read, but must not be erased or written by the diagnostic client.

Use the same diagnostic connection for all operations:

| Request | Positive response | Operation |
| --- | --- | --- |
| 23 44 [address:4] [size:4] | 63 [data] | Read 1–512 bytes |
| 3D 44 [address:4] [size:4] [data] | 7D 44 [address:4] [size:4] | Write 2–512 bytes |
| 31 01 FF 01 [address:4] | 71 01 FF 01 | Erase one 8 KiB sector |

All fields are big endian. Writes must have even address and size, stay within
one 512-byte page, and target erased bytes or repeat exactly the existing data.
The backend reads back every write. Reads may have odd address/size.
Erase addresses must be aligned to 8 KiB. The erase routine does not erase any
internal flash. It returns NRC 0x78 while erase is active, then 0x71 01 FF 01 on completion.

Example: erase 0x90000000, write two bytes, read them back:

```
31 01 FF 01 90 00 00 00
3D 44 90 00 00 00 00 00 00 02 12 34
23 44 90 00 00 00 00 00 00 02
```

Raw QSPI operations do not modify the internal application validity record.
To leave Programming Session after QSPI-only access, the previous application
must already be valid. Do not erase or write the mirrored configuration copies
without preserving the data needed by the application. The existing PC HEX
flasher is internal-flash-only; these QSPI commands are available over UDS
to a diagnostic client. No automatic sector preservation or QSPI HEX import.
