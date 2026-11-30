/*
 * bootloader_layout.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_BOOTLOADER_LAYOUT_H_
#define COMMON_INC_BOOTLOADER_LAYOUT_H_

#include <stdint.h>
#include <stdbool.h>

#define BOOTLOADER_FLASH_ADDRESS       0x08000000u
#define BOOTLOADER_CM7_ADDRESS         0x08040000u
#define BOOTLOADER_CM4_ADDRESS         0x08100000u
#define BOOTLOADER_FLASH_END           0x08200000u

#define BOOTLOADER_CM7_STACK_START     0x20000000u
#define BOOTLOADER_CM7_STACK_END       0x20020000u
#define BOOTLOADER_CM4_STACK_START     0x10000000u
#define BOOTLOADER_CM4_STACK_END       0x10020000u

#define BOOTLOADER_QSPI_ADDRESS        0x90000000u
#define BOOTLOADER_QSPI_SIZE           0x00800000u
#define BOOTLOADER_QSPI_SECTOR_SIZE    0x00002000u
#define BOOTLOADER_QSPI_PAGE_SIZE      512u
#define BOOTLOADER_QSPI_END            (BOOTLOADER_QSPI_ADDRESS + BOOTLOADER_QSPI_SIZE)
#define BOOTLOADER_QSPI_WRITABLE_END   (BOOTLOADER_QSPI_END - BOOTLOADER_QSPI_SECTOR_SIZE)

#define BOOTLOADER_SECTOR_SIZE         0x00020000u
#define BOOTLOADER_WORD_SIZE           32u

#define BOOTLOADER_BANK_SECTORS        ((BOOTLOADER_CM4_ADDRESS - BOOTLOADER_FLASH_ADDRESS) / BOOTLOADER_SECTOR_SIZE)
#define BOOTLOADER_RESERVED_SECTORS    ((BOOTLOADER_CM7_ADDRESS - BOOTLOADER_FLASH_ADDRESS) / BOOTLOADER_SECTOR_SIZE)

static inline bool bootloader_internal_range_valid(uint32_t address, uint32_t length)
{
  return address >= BOOTLOADER_CM7_ADDRESS && address < BOOTLOADER_FLASH_END &&
      length != 0u && length <= BOOTLOADER_FLASH_END - address &&
      (address % BOOTLOADER_WORD_SIZE) == 0u && (length % BOOTLOADER_WORD_SIZE) == 0u;
}

static inline bool bootloader_qspi_range_valid(uint32_t address, uint32_t length, bool write)
{
  uint32_t end = write ? BOOTLOADER_QSPI_WRITABLE_END : BOOTLOADER_QSPI_END;

  return address >= BOOTLOADER_QSPI_ADDRESS && address < end &&
      length != 0u && length <= end - address;
}

static inline bool bootloader_qspi_page_valid(uint32_t address, uint32_t length)
{
  return bootloader_qspi_range_valid(address, length, true) &&
      ((address | length) & 1u) == 0u &&
      length <= BOOTLOADER_QSPI_PAGE_SIZE - (address % BOOTLOADER_QSPI_PAGE_SIZE);
}

#endif /* COMMON_INC_BOOTLOADER_LAYOUT_H_ */
