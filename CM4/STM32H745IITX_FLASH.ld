/*
******************************************************************************
**
**  File        : LinkerScript.ld
**
**  Author      : STM32CubeIDE
**
**  Abstract    : Linker script for STM32H7 series
**                1024Kbytes FLASH and 288Kbytes RAM
**
**                Set heap size, stack size and stack location according
**                to application requirements.
**
**                Set memory bank area and size if external memory is used.
**
**  Target      : STMicroelectronics STM32
**
**  Distribution: The file is distributed as is, without any warranty
**                of any kind.
**
*****************************************************************************
** @attention
**
** Copyright (c) 2023 STMicroelectronics.
** All rights reserved.
**
** This software is licensed under terms that can be found in the LICENSE file
** in the root directory of this software component.
** If no LICENSE file comes with this software, it is provided AS-IS.
**
****************************************************************************
*/

/* Entry Point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack */
_estack = ORIGIN(RAM) + LENGTH(RAM); /* end of RAM */
/* Generate a link error if heap and stack don't fit into RAM */
_Min_Stack_Size = 0x1000; /* required amount of stack */

/* Specify the memory areas */
MEMORY
{
	FLASH (rx)     			: ORIGIN = 0x08100000, LENGTH = 1024K
	RAM (xrw)      			: ORIGIN = 0x10000000, LENGTH = 128K
	RAM_D2_SHARED (xrw) : ORIGIN = 0x10020000, LENGTH = 160K
  RAM_D3 (xrw)   			: ORIGIN = 0x38000000, LENGTH = 64K
  BKPSRAM (xrw)  			: ORIGIN = 0x38800000, LENGTH = 4K
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into FLASH */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector)) /* Startup code */
    . = ALIGN(4);
  } >FLASH

  /* The program code and other data goes into FLASH */
  .text :
  {
    . = ALIGN(4);
    *(.text)           /* .text sections (code) */
    *(.text*)          /* .text* sections (code) */
    *(.glue_7)         /* glue arm to thumb code */
    *(.glue_7t)        /* glue thumb to arm code */
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;        /* define a global symbols at end of code */
  } >FLASH

  /* Constant data goes into FLASH */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)        /* .rodata* sections (constants, strings, etc.) */
    . = ALIGN(4);
  } >FLASH

  .ARM.extab   : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  .preinit_array (READONLY) :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH
  .init_array (READONLY) :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH
  .fini_array (READONLY) :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* used by the startup to initialize data */
  _sidata = LOADADDR(.data);

  /* Initialized data sections goes into RAM, load LMA copy after code */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;        /* create a global symbol at data start */
    *(.data)           /* .data sections */
    *(.data*)          /* .data* sections */
    *(.RamFunc)        /* .RamFunc sections */
    *(.RamFunc*)       /* .RamFunc* sections */

    . = ALIGN(4);
    _edata = .;        /* define a global symbol at data end */
  } >RAM AT> FLASH


  /* Uninitialized data section */
  . = ALIGN(4);
  .bss :
  {
    /* This is used by the startup in order to initialize the .bss section */
    _sbss = .;         /* define a global symbol at bss start */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;         /* define a global symbol at bss end */
    __bss_end__ = _ebss;
  } >RAM

  /* Communication contexts are explicitly cleared by router_init/doip_init. */
  .commbss (NOLOAD) :
  {
    . = ALIGN(32);
    *(.commbss)
    *(.commbss*)
    . = ALIGN(32);
  } >RAM_D3

  /* Uninitialized data section into "RAM" Ram type memory */
  . = ALIGN(4);
  .sharedbss (NOLOAD) :
  {
    /* This is used by the startup in order to initialize the .rambss section */
    _ssharedbss = .;         /* define a global symbol at rambss start */
    __sharedbss_start__ = _ssharedbss;
    
    . = ALIGN(32);
    KEEP(*(.sharedbss.uds_session))
    . = ALIGN(32);
    *(.sharedbss.fifo_cm7_to_cm4_headers)
    . = ALIGN(32);
    *(.sharedbss.fifo_cm4_to_cm7_headers)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm7_to_cm4_headers)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm4_to_cm7_headers)
    . = ALIGN(32);
    *(.sharedbss.transfer_cm7_to_cm4_headers)
    . = ALIGN(32);
    *(.sharedbss.transfer_cm4_to_cm7_headers)
    . = ALIGN(32);
    *(.sharedbss.rpc_cm7_to_cm4_headers)
    . = ALIGN(32);
    *(.sharedbss.rpc_cm4_to_cm7_headers)
    
    . = ALIGN(32);
    *(.sharedbss.fifo_cm7_to_cm4_buffers)
    . = ALIGN(32);
    *(.sharedbss.fifo_cm4_to_cm7_buffers)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm7_to_cm4_descriptors)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm4_to_cm7_descriptors)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm7_to_cm4_buffers)
    . = ALIGN(32);
    *(.sharedbss.buffer_cm4_to_cm7_buffers)
    . = ALIGN(32);
    *(.sharedbss.rpc_cm7_to_cm4_buffers)
    . = ALIGN(32);
    *(.sharedbss.rpc_cm4_to_cm7_buffers)
    
    . = ALIGN(32);
    *(.sharedbss.sharedmemory)
    
    . = ALIGN(32);
    *(.sharedbss)
    *(.sharedbss*)

    . = ALIGN(4);
    _esharedbss = .;         /* define a global symbol at rambss end */
    __sharedbss_end__ = _esharedbss;
  } >RAM_D2_SHARED

  /* User_heap_stack section, used to check that there is enough RAM left */
  ._user_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /* Remove information from the standard libraries */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}


