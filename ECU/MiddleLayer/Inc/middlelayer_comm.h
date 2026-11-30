/*
 * middlelayer_comm.h
 *
 *  Created on: Oct 23, 2025
 *      Author: VHEMaster
 */

#ifndef MIDDLELAYER_INC_MIDDLELAYER_COMM_H_
#define MIDDLELAYER_INC_MIDDLELAYER_COMM_H_

#include "errors.h"

error_t middlelayer_comm_init(void);
#ifdef BOOTLOADER
error_t middlelayer_comm_bootloader_configure(void);
#endif /* BOOTLOADER */
void middlelayer_comm_loop_main(void);
void middlelayer_comm_loop_slow(void);
void middlelayer_comm_loop_comm(void);

#endif /* MIDDLELAYER_INC_MIDDLELAYER_COMM_H_ */
