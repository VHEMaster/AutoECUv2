/* CM7 bootloader: all runtime instructions, constants and vectors in AXI SRAM. */
ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)   : ORIGIN = 0x08000000, LENGTH = 256K
  RAM (xrw)    : ORIGIN = 0x24000000, LENGTH = 512K
  DTCMRAM (rw) : ORIGIN = 0x20000000, LENGTH = 128K
  RAM_D2 (rw)  : ORIGIN = 0x30000000, LENGTH = 288K
  RAM_D3 (rw)  : ORIGIN = 0x38000000, LENGTH = 64K
}

_estack = ORIGIN(DTCMRAM) + LENGTH(DTCMRAM);
_Min_Stack_Size = 0x4000;
SECTIONS
{
  .boot : {
    KEEP(*(.boot_vector))
    KEEP(*(.boot_text))
    . = ALIGN(4);
  } > FLASH

  .runtime : {
    _sruntime = .;
    KEEP(*(.isr_vector))
    *(.text .text.* .glue_7 .glue_7t)
    *(.rodata .rodata.* .constdata .constdata.*)
    *(.itcm_func .itcm_func.*)
    *(.data .data.* .ramdata .ramdata.*)
    *(.RamFunc .RamFunc.*)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
  } > RAM AT> FLASH
  _siruntime = LOADADDR(.runtime);

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) . = ALIGN(4); } > RAM AT> FLASH
  .ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; . = ALIGN(4); } > RAM AT> FLASH
  _eruntime = .;
  ASSERT((_eruntime - _sruntime) == (LOADADDR(.ARM.exidx) + SIZEOF(.ARM.exidx) - _siruntime), "Runtime load layout mismatch")

  .bss (NOLOAD) : {
    . = ALIGN(32);
    _sbss = .;
    *(.bss .bss.* COMMON)
    *(.rambss .rambss.* .sharedbss .sharedbss.*)
    . = ALIGN(32);
    _ebss = .;
    _end = .;
    end = .;
  } > RAM
  .dmabss (NOLOAD) : {
    . = ALIGN(32);
    _sdmabss = .;
    *(.dmabss .dmabss.*)
    . = ALIGN(32);
    _edmabss = .;
  } > RAM_D2
  .commbss (NOLOAD) : {
    . = ALIGN(32);
    _scommbss = .;
    *(.commbss .commbss.*)
    . = ALIGN(32);
    _ecommbss = .;
  } > RAM_D3
  .stack ORIGIN(DTCMRAM) + LENGTH(DTCMRAM) - _Min_Stack_Size (NOLOAD) : { . += _Min_Stack_Size; } > DTCMRAM
  /DISCARD/ : { *(.note.GNU-stack) }
  .ARM.attributes 0 : { *(.ARM.attributes) }
}
ASSERT(LOADADDR(.ARM.exidx) + SIZEOF(.ARM.exidx) <= ORIGIN(FLASH) + LENGTH(FLASH), "Bootloader exceeds 256 KiB")
