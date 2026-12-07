/*
 * etc_fsm.h
 *
 *  Created on: May 16, 2024
 *      Author: VHEMaster
 */

#ifndef MODULES_ETC_INC_ETC_FSM_H_
#define MODULES_ETC_INC_ETC_FSM_H_

#include "etc.h"

error_t etc_fsm(etc_ctx_t *ctx);
error_t etc_powermoding_fsm(etc_ctx_t *ctx, bool position_valid, time_us_t now);
error_t etc_powermoding_stop(etc_ctx_t *ctx);

#endif /* MODULES_ETC_INC_ETC_FSM_H_ */
