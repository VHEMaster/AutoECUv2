/*
 * tunerstudio_types.h
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_
#define COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_

#include "common.h"
#include "calibration_memory_types.h"
#include "versioned_tunerstudio.h"
#include "config_comm_types.h"
#include "tunerstudio_arbiter.h"
#include "rs422.h"
#include "usb.h"

typedef void (*tunerstudio_error_callback_t)(tunerstudio_ctx_t *ctx, error_t error, void *userdata);

typedef struct {
    ecu_comm_rs422_t rs422_instance;
    rs422_ctx_t *rs422_ctx;
    ecu_comm_usb_t usb_instance;
    usb_ctx_t *usb_ctx;
    tunerstudio_error_callback_t error_callback;
    void *callback_userdata;
}tunerstudio_init_ctx_t;

typedef struct {
    uint32_t generation;
    uint32_t rx_generation;

    bool requested;
    bool available;
    error_t error_code;
}tunerstudio_rs422_ctx_t;

#define TUNERSTUDIO_RUNTIME_SLOTS    853u
#define TUNERSTUDIO_IO_BINDINGS      51u
#define TUNERSTUDIO_IO_SLOTS         217u

typedef struct {
    uint16_t first;
    uint16_t count;
}tunerstudio_io_binding_t;

typedef struct {
    uint32_t milliseconds;
    float values[TUNERSTUDIO_RUNTIME_SLOTS];
    uint8_t valid[(TUNERSTUDIO_RUNTIME_SLOTS + 7u) / 8u];
    uint8_t reserved;
    uint8_t io_valid[(TUNERSTUDIO_IO_SLOTS + 7u) / 8u];
    tunerstudio_io_binding_t io[TUNERSTUDIO_IO_BINDINGS];
}tunerstudio_runtime_t;

typedef struct {
    uint32_t last_rx;
    uint16_t received;
    uint16_t discard;
    uint16_t runtime_next;
    tunerstudio_runtime_t runtime;
}tunerstudio_stream_t;

typedef enum {
  TUNERSTUDIO_RPC_IDLE = 0,
  TUNERSTUDIO_RPC_HEADER,
  TUNERSTUDIO_RPC_READ,
  TUNERSTUDIO_RPC_MERGE,
  TUNERSTUDIO_RPC_WRITE,
  TUNERSTUDIO_RPC_WRITE_MERGED
}tunerstudio_rpc_state_t;

typedef struct {
    ecu_calibration_memory_address_t address;
    uint16_t offset;
    uint16_t count;
    uint16_t pos;
    uint16_t chunk;
    uint16_t prefix;
    uint16_t bytes;
    tunerstudio_rpc_state_t state;
    bool in_flight;
    ecu_calibration_memory_header_t header;
    uint8_t merge[ECU_CALIBRATION_MEMORY_BYTES_MAX];
}tunerstudio_rpc_t;

typedef struct {
    uint32_t generation;
    uint32_t usb_generation;

    bool requested;
    bool available;
    error_t error_code;
}tunerstudio_vcp_ctx_t;

typedef struct tunerstudio_ctx_tag {
    tunerstudio_config_t config;
    tunerstudio_init_ctx_t init;
    bool initialized;
    bool configured;
    ATOMIC_LOCK_TYPE lock;

    uint32_t generation;
    tunerstudio_arbiter_t arbiter;
    tunerstudio_stream_t stream;
    tunerstudio_rs422_ctx_t rs422;
    tunerstudio_vcp_ctx_t vcp;
    tunerstudio_rpc_t rpc;

}tunerstudio_ctx_t;

#endif /* COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_ */
