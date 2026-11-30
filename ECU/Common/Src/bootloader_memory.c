/*
 * bootloader_memory.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifdef BOOTLOADER

#include "bootloader_memory.h"
#include "bootloader_layout.h"
#include "internal_flash.h"
#include "bootloader_storage.h"

error_t bootloader_memory_read(uint32_t address, uint8_t *data, uint16_t length)
{
  error_t err = E_PARAM;

  if(bootloader_internal_range_valid(address, length)) {
    err = internal_flash_read(address, data, length);
  } else if(bootloader_qspi_range_valid(address, length, false)) {
    err = bootloader_storage_qspi_read(address, data, length);
  }

  return err;
}

error_t bootloader_memory_write(uint32_t address, const uint8_t *data, uint16_t length)
{
  error_t err = E_PARAM;

  if(bootloader_internal_range_valid(address, length)) {
    err = internal_flash_write(address, data, length);
  } else if(bootloader_qspi_page_valid(address, length)) {
    err = bootloader_storage_qspi_write(address, data, length);
  }

  return err;
}

#endif /* BOOTLOADER */
