/*
 * config_ipc_fifo.h
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: VHEMaster
 */

#ifndef CONFIG_IPC_INC_CONFIG_IPC_FIFO_H_
#define CONFIG_IPC_INC_CONFIG_IPC_FIFO_H_

#include "config_common_types.h"

#define ECU_IPC_FIFO_CM7_TO_CM4_BUFFER_SIZE_1 (128u) // Unused
#define ECU_IPC_FIFO_CM7_TO_CM4_BUFFER_SIZE_2 (128u) // Unused

#define ECU_IPC_FIFO_CM4_TO_CM7_BUFFER_SIZE_1 (128u) // EXTERNAL parameter updates
#define ECU_IPC_FIFO_CM4_TO_CM7_BUFFER_SIZE_2 (128u) // Unused

typedef struct {
    uint32_t buffer_1[ECU_IPC_FIFO_CM7_TO_CM4_BUFFER_SIZE_1];
    uint32_t buffer_2[ECU_IPC_FIFO_CM7_TO_CM4_BUFFER_SIZE_2];
}ecu_ipc_fifo_cm7_to_cm4_buffers_t;

typedef struct {
    ecu_config_common_external_parameter_t buffer_1[ECU_IPC_FIFO_CM4_TO_CM7_BUFFER_SIZE_1];
    uint32_t buffer_2[ECU_IPC_FIFO_CM4_TO_CM7_BUFFER_SIZE_2];
}ecu_ipc_fifo_cm4_to_cm7_buffers_t;

#endif /* CONFIG_IPC_INC_CONFIG_IPC_FIFO_H_ */
