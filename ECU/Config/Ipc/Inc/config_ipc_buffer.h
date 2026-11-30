/*
 * config_ipc_buffer.h
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: VHEMaster
 */

#ifndef CONFIG_IPC_INC_CONFIG_IPC_BUFFER_H_
#define CONFIG_IPC_INC_CONFIG_IPC_BUFFER_H_

#include "ipc_buffer_types.h"

#define ECU_IPC_BUFFER_CM7_TO_CM4_BUFFER_SIZE_1         (16384u) // Unused payload buffer
#define ECU_IPC_BUFFER_CM7_TO_CM4_BUFFER_SIZE_2         (16384u) // Unused payload buffer

#define ECU_IPC_BUFFER_CM7_TO_CM4_DESCRIPTORS_COUNT_1   (64u) // Unused payload descriptors
#define ECU_IPC_BUFFER_CM7_TO_CM4_DESCRIPTORS_COUNT_2   (64u) // Unused payload descriptors

#define ECU_IPC_BUFFER_CM4_TO_CM7_BUFFER_SIZE_1         (16384u) // Unused payload buffer
#define ECU_IPC_BUFFER_CM4_TO_CM7_BUFFER_SIZE_2         (16384u) // Unused payload buffer

#define ECU_IPC_BUFFER_CM4_TO_CM7_DESCRIPTORS_COUNT_1   (64u) // Unused payload descriptors
#define ECU_IPC_BUFFER_CM4_TO_CM7_DESCRIPTORS_COUNT_2   (64u) // Unused payload descriptors

typedef struct {
    ipc_buffer_descriptor_t descriptors_1[ECU_IPC_BUFFER_CM7_TO_CM4_DESCRIPTORS_COUNT_1];
    ipc_buffer_descriptor_t descriptors_2[ECU_IPC_BUFFER_CM7_TO_CM4_DESCRIPTORS_COUNT_2];
}ecu_ipc_buffer_cm7_to_cm4_descriptors_t;

typedef struct {
    uint8_t buffer_1[ECU_IPC_BUFFER_CM7_TO_CM4_BUFFER_SIZE_1];
    uint8_t buffer_2[ECU_IPC_BUFFER_CM7_TO_CM4_BUFFER_SIZE_2];
}ecu_ipc_buffer_cm7_to_cm4_buffers_t;

typedef struct {
    ipc_buffer_descriptor_t descriptors_1[ECU_IPC_BUFFER_CM4_TO_CM7_DESCRIPTORS_COUNT_1];
    ipc_buffer_descriptor_t descriptors_2[ECU_IPC_BUFFER_CM4_TO_CM7_DESCRIPTORS_COUNT_2];
}ecu_ipc_buffer_cm4_to_cm7_descriptors_t;

typedef struct {
    uint8_t buffer_1[ECU_IPC_BUFFER_CM4_TO_CM7_BUFFER_SIZE_1];
    uint8_t buffer_2[ECU_IPC_BUFFER_CM4_TO_CM7_BUFFER_SIZE_2];
}ecu_ipc_buffer_cm4_to_cm7_buffers_t;

#endif /* CONFIG_IPC_INC_CONFIG_IPC_BUFFER_H_ */
