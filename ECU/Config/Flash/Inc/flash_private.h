/*
 * flash_private.h
 *
 *  Created on: 6 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "flash.h"
#include "flash_fsm.h"

#ifndef CONFIG_FLASH_INC_FLASH_PRIVATE_H_
#define CONFIG_FLASH_INC_FLASH_PRIVATE_H_

error_t flash_powermoding_hold_acquire(flash_runtime_ctx_t *ctx);
error_t flash_powermoding_hold_release(flash_runtime_ctx_t *ctx);

#endif /* CONFIG_FLASH_INC_FLASH_PRIVATE_H_ */
