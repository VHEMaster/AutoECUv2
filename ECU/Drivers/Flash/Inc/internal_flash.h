/*
 * internal_flash.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef DRIVERS_FLASH_INC_INTERNAL_FLASH_H_
#define DRIVERS_FLASH_INC_INTERNAL_FLASH_H_

#include "common.h"
#include "bootloader_layout.h"

/* Bootloader only. The vector table and all runtime code/data accessed while
 * flash is busy must be in RAM. FLASH_IRQHandler must call HAL_FLASH_IRQHandler.
 */
error_t internal_flash_erase_start(void);
error_t internal_flash_erase_poll(void);
error_t internal_flash_write(uint32_t address, const uint8_t *data, uint16_t length);
error_t internal_flash_read(uint32_t address, uint8_t *data, uint16_t length);

#endif /* DRIVERS_FLASH_INC_INTERNAL_FLASH_H_ */
