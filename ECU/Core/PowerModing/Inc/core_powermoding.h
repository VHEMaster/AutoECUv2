/*
 * core_powermoding.h
 *
 *  Created on: Dec 6, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_POWERMODING_INC_POWERMODING_H_
#define CORE_POWERMODING_INC_POWERMODING_H_

#include "core.h"

error_t core_powermoding_init(ecu_core_ctx_t *ctx);
void core_powermoding_loop_slow(ecu_core_ctx_t *ctx);

#endif /* CORE_POWERMODING_INC_POWERMODING_H_ */
