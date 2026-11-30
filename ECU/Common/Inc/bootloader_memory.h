/*
 * bootloader_memory.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_BOOTLOADER_MEMORY_H_
#define COMMON_INC_BOOTLOADER_MEMORY_H_

#include "errors.h"
#include <stdint.h>

error_t bootloader_memory_read(uint32_t address, uint8_t *data, uint16_t length);
error_t bootloader_memory_write(uint32_t address, const uint8_t *data, uint16_t length);

#endif /* COMMON_INC_BOOTLOADER_MEMORY_H_ */
