/*
 * powermoding_ipc.h
 *
 *  Created on: Dec 6, 2026
 */

#ifndef POWERMODING_INC_POWERMODING_IPC_H_
#define POWERMODING_INC_POWERMODING_IPC_H_

#include "powermoding_types.h"

error_t powermoding_ipc_init(ecu_powermoding_ipc_ctx_t *ctx);

#ifdef CORE_CM4
error_t powermoding_ipc_call(ecu_powermoding_ipc_ctx_t *ctx, uint32_t func,
    uint32_t user, uint32_t request, const void *output, uint32_t *response);
#endif /* CORE_CM4 */

#endif /* POWERMODING_INC_POWERMODING_IPC_H_ */
