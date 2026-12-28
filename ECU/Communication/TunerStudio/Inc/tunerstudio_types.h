/*
 * tunerstudio_types.h
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_
#define COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_

#include "common.h"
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

typedef struct {
    uint32_t last_rx;
    uint16_t received;
    uint16_t discard;
}tunerstudio_stream_t;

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

}tunerstudio_ctx_t;

#endif /* COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_TYPES_H_ */
