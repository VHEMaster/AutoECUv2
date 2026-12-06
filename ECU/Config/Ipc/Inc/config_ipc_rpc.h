/*
 * config_ipc_rpc.h
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: VHEMaster
 */

#ifndef CONFIG_IPC_INC_CONFIG_IPC_RPC_H_
#define CONFIG_IPC_INC_CONFIG_IPC_RPC_H_

#include "common.h"

#define ECU_IPC_RPC_CM7_TO_CM4_BUFFER_SIZE_1 (8192u) // Communication control and data
#define ECU_IPC_RPC_CM4_TO_CM7_BUFFER_SIZE_1 (8192u) // Global configuration access and PowerModing

typedef struct {
    uint8_t buffer_1[ECU_IPC_RPC_CM7_TO_CM4_BUFFER_SIZE_1];
}ecu_ipc_rpc_cm7_to_cm4_buffers_t;

typedef struct {
    uint8_t buffer_1[ECU_IPC_RPC_CM4_TO_CM7_BUFFER_SIZE_1];
}ecu_ipc_rpc_cm4_to_cm7_buffers_t;

#endif /* CONFIG_IPC_INC_CONFIG_IPC_RPC_H_ */
