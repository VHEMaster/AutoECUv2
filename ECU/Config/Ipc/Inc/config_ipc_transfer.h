/*
 * config_ipc_transfer.h
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: VHEMaster
 */

#ifndef CONFIG_IPC_INC_CONFIG_IPC_TRANSFER_H_
#define CONFIG_IPC_INC_CONFIG_IPC_TRANSFER_H_

#include "ipc_transfer_types.h"

// Transfer uses caller-provided memory; only the headers are allocated in shared memory.
typedef struct {
    ipc_transfer_header_ctx_t header_1;
    ipc_transfer_header_ctx_t header_2;
}ecu_ipc_transfer_headers_t;

#endif /* CONFIG_IPC_INC_CONFIG_IPC_TRANSFER_H_ */
