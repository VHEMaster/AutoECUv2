/*
 * powermoding.h
 *
 *  Created on: Aug 16, 2025
 *      Author: VHEMaster
 */

#ifndef POWERMODING_INC_POWERMODING_H_
#define POWERMODING_INC_POWERMODING_H_

#include "powermoding_types.h"

error_t powermoding_init(void);

#ifdef CORE_CM7
error_t powermoding_get_ctx(ecu_powermoding_ctx_t **powermoding_ctx);
error_t powermoding_set_config(const ecu_config_powermoding_t *config);

void powermoding_loop_slow(void);

bool powermoding_shutdown_requested(void);
error_t powermoding_shutdown_strategy_get(ecu_powermoding_shutdown_strategy_t *strategy);
void powermoding_wakeup(void);

void powermoding_set_state_flag(ecu_powermoding_state_flag_t mask);
void powermoding_clear_state_flag(ecu_powermoding_state_flag_t mask);
#endif /* CORE_CM7 */

error_t powermoding_get_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t *p_mode_request);
error_t powermoding_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t mode_request);
error_t powermoding_user_reset(ecu_powermoding_user_t user);
error_t powermoding_mode_get(ecu_powermoding_mode_t *mode);

bool powermoding_loop_main(void);
bool powermoding_is_quiesced(void);

#endif /* POWERMODING_INC_POWERMODING_H_ */
