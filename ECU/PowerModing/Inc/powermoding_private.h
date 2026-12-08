/*
 * powermoding_private.h
 *
 *  Created on: Sep 28, 2025
 *      Author: VHEMaster
 */

#ifndef POWERMODING_INC_POWERMODING_PRIVATE_H_
#define POWERMODING_INC_POWERMODING_PRIVATE_H_

#include "common.h"
#include "powermoding_types.h"

void powermoding_mcu_sleep_standby_aquire(ecu_powermoding_ctx_t *ctx);
void powermoding_mcu_sleep_standby_release(ecu_powermoding_ctx_t *ctx);
void powermoding_power_shutdown_aquire(ecu_powermoding_ctx_t *ctx);
void powermoding_power_shutdown_release(ecu_powermoding_ctx_t *ctx);
void powermoding_get_mode_requested(ecu_powermoding_ctx_t *ctx);
bool powermoding_get_state_flag(ecu_powermoding_ctx_t *ctx, ecu_powermoding_state_flag_t mask);

#endif /* POWERMODING_INC_POWERMODING_PRIVATE_H_ */
