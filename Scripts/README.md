# AutoECUv2 external flashing

Windows, PowerShell 5.1 and STM32CubeProgrammer CLI.

## Installation

Copy all four `.cmd` files and `Flash.ps1` into the `Scripts` directory in the repository root. Keep all `.launch` files there as well:

```text
AutoECUv2/
├── Scripts/
│   ├── Flash_CM7.cmd
│   ├── Flash_CM4.cmd
│   ├── Flash_DualCore.cmd
│   ├── Flash.ps1
│   ├── AutoECUv2_CM7 Build_Debug.launch
│   ├── AutoECUv2_CM4 Build_Debug.launch
│   └── AutoEcuV2_DualCore Debug.launch
├── CM7/
│   └── <build directory>/AutoECUv2_CM7.elf
└── CM4/
    └── <build directory>/AutoECUv2_CM4.elf
```

The project root is the parent of the script directory, not the current working directory. Launch lookup starts in `Scripts`, and still supports legacy locations and the workspace fallback. Relative ELF paths in a launch are resolved against the corresponding CM7 or CM4 project.

Existing `.launch` files are not included or modified by the archive.

A CubeIDE Launch Group is supported: enabled child launch configurations are resolved by name; only entries with `fDownload=true` are selected. Both cores must have a download-enabled ELF in the group (or in the combined hardware launch). No guessed filenames or fallback firmware.

Build the firmware in CubeIDE first. These scripts do **not** run a build, GDB server, or launch custom debug commands. They set the core boot option bytes to `BCM4=0` and `BCM7=1` after writing and verifying the selected images; CM7 starts CM4 explicitly during application startup.

## Usage

From the `Scripts` directory:

```bat
Flash_CM7.cmd
Flash_CM4.cmd
Flash_DualCore.cmd
```

Additional examples:

```bat
Flash_DualCore.cmd -DryRun
Flash_DualCore.cmd -LaunchFile "C:\path\AutoEcuV2_DualCore Debug.launch"
Flash_CM7.cmd -Serial 0123456789ABCDEF -Frequency 4000
```

From the repository root:

```bat
Scripts\Flash_DualCore.cmd -DryRun
```

If the configurations are local to a CubeIDE workspace, set:

```bat
set "CUBEIDE_WORKSPACE=C:\path\to\workspace"
```

## CubeProgrammer discovery

The programmer is searched for in the following order:

1. Explicit `-Programmer` argument.
2. `CUBEPROGRAMMER_CLI` environment variable.
3. `PATH`.
4. Standard standalone installation.
5. Usual CubeIDE bundled locations.

For a nonstandard installation:

```bat
set "CUBEPROGRAMMER_CLI=C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
```

## ST-LINK serial number

Each `.cmd` contains an optional serial number override, empty by default:

```bat
set "STLINK_SN="
```

Leave it empty to use the serial number from the selected `.launch` configurations. Set it independently in each CMD only when an override is needed:

```bat
set "STLINK_SN=0123456789ABCDEF"
```

Serial number selection priority:

1. Explicit `-Serial` argument.
2. Nonempty `STLINK_SN` in the CMD file.
3. Enabled serial number from the selected `.launch` configurations.
4. CubeProgrammer's default probe selection if no serial is specified.

The `.launch` files themselves are not modified.

## Connection and flashing

SWD frequency uses the CLI default unless `-Frequency` (kHz) is supplied. All scripts deliberately use AP0 (CM7) and connect under reset (requires NRST connected).

Flash belongs to the same chip, not to separate programmers. Both scripts for individual cores still reset the whole MCU on successful completion.

ELF load addresses are checked against the project linker banks:

| Core | Flash start | Flash end |
| --- | --- | --- |
| CM7_BL | `0x08000000` | `0x0803FFFF` |
| CM7 | `0x08040000` | `0x080FFFFF` |
| CM4 | `0x08100000` | `0x081FFFFF` |

Only nonempty `PT_LOAD` segments are checked; RAM-only or nonstandard load images are rejected. Flash addresses come from ELF, not from command-line offsets. No mass erase is performed. Normal CubeProgrammer sector erase is used.

DualCore performs CM4 write and verify, CM7 write and verify, then set the core boot option bytes and reset in one CLI call.

The command returns the programmer's exit code. Input errors return `1`.

## Verification and limitations

The scripts were written for the standard CubeIDE XML/JSON format. The actual local `.launch` files were not tracked in GitHub during implementation; use `-DryRun` to check resolved images and the generated command before flashing.

Windows PowerShell and STM32CubeProgrammer were not available in the original authoring environment. No live device flash was performed.

## Resident bootloader installation

Import and build `lwip-static-bl`, `usbd-static-bl` and `CM7_BL` in CubeIDE, in the same build configuration. Install the loader first, for example:

```bat
Flash_CM7_BL.cmd -Image ..\CM7_BL\Build_Release\AutoECUv2_CM7_BL.elf -DryRun
Flash_CM7_BL.cmd -Image ..\CM7_BL\Build_Release\AutoECUv2_CM7_BL.elf
```

Use an explicit `-Serial` when bypassing launch lookup with `-Image`. An existing shared CM7_BL launch can also be selected with `-LaunchFile`. The loader and application ranges are checked separately; application updates never erase the loader sectors. On a fresh installation the QSPI validity record is absent, so the loader remains in recovery mode. Install both application HEX files in one UDS programming transaction to establish the validity record. Do not boot a relocated application without a resident loader. Verify BCM4=0, BCM7=1 and the normal boot addresses (CM7 0x08000000, CM4 0x08100000) with CubeProgrammer.
