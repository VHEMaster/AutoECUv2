/*
 * bootloader_storage.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_FLASH_INC_BOOTLOADER_STORAGE_H_
#define CONFIG_FLASH_INC_BOOTLOADER_STORAGE_H_

#include "qspi.h"

error_t bootloader_storage_init(qspi_ctx_t *ctx);
error_t bootloader_storage_is_valid(bool *valid);
error_t bootloader_storage_invalidate(void);
error_t bootloader_storage_complete(void);

#endif /* CONFIG_FLASH_INC_BOOTLOADER_STORAGE_H_ */
