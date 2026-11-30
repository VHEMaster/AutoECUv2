/*
 * bootloader_boot.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_BOOTLOADER_BOOT_H_
#define COMMON_INC_BOOTLOADER_BOOT_H_

#include "common.h"
#include "bootloader_layout.h"

typedef enum {
  BOOTLOADER_REQUEST_NONE = 0,
  BOOTLOADER_REQUEST_PROGRAMMING,
  BOOTLOADER_REQUEST_APPLICATION,
}bootloader_request_t;

error_t bootloader_boot_prepare(void);
error_t bootloader_boot_reset(bootloader_request_t request);

#ifdef BOOTLOADER
bootloader_request_t bootloader_boot_request_get(void);
bool bootloader_boot_application_valid(void);
void bootloader_boot_application_start(void) __attribute__((noreturn));
#endif /* BOOTLOADER */

#endif /* COMMON_INC_BOOTLOADER_BOOT_H_ */
